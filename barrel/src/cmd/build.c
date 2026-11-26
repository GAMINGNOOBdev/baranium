#include <baranium/string_util.h>
#include <baranium/file_util.h>
#include <baranium/logging.h>
#include <operations.h>
#include <commands.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <toml.h>
#include <util.h>

#if BARANIUM_PLATFORM == BARANIUM_PLATFORM_WINDOWS
#   define OS_DELIMITER '\\'
#else
#   define OS_DELIMITER '/'
#endif

// the latest version of a library is nice to have, but not required (there might be no internet connection)
static void cmd_build_update_library(const char* name, const char* directory)
{
    // without its own repository git would update the repository of the project itself
    char* repository = strdup(stringf("%s/.git", directory));
    int isRepository = baranium_file_util_directory_exists(repository);
    free(repository);
    if (!isRepository)
        return;

    process_args pull = {NULL, 0};
    process_args_add(&pull, "git");
    process_args_add(&pull, "pull");
    process_args_add(&pull, "--ff-only");
    process_args_add(&pull, "--quiet");
    if (run_process(&pull, directory) != 0)
        LOGWARNING("Unable to update library '%s', continuing with the current version", name);
}

static int cmd_build_library(toml_property* library)
{
    const char* name = library->name;
    if (!is_valid_name(name))
    {
        LOGERROR("Invalid library name '%s'", name);
        return 1;
    }
    if (library->type != TOML_PROPERTY_TYPE_STRING || library->value.stringValue == NULL || library->value.stringValue[0] == 0)
    {
        LOGERROR("Invalid project file, source of library '%s' has to be a (non-empty) string", name);
        return 1;
    }

    LOGINFO("Building library %s", name);
    const char* source = library->value.stringValue;
    char* directory = strdup(stringf(".build/%s", name));
    int status = 0;

    // git refuses to clone into a directory that already exists, which is the case for every build after the first one
    if (baranium_file_util_directory_exists(directory))
        cmd_build_update_library(name, directory);
    else
    {
        process_args clone = {NULL, 0};
        process_args_add(&clone, "git");
        process_args_add(&clone, "clone");
        process_args_add(&clone, "--");
        process_args_add(&clone, source);
        process_args_add(&clone, directory);
        status = run_process(&clone, NULL);
        if (status != 0)
        {
            LOGERROR("Unable to clone library '%s' from source '%s'", name, source);
            free(directory);
            return status;
        }
    }

    const char* operations[] = { "build", "install" };
    for (int i = 0; i < 2 && status == 0; i++)
    {
        process_args operation = {NULL, 0};
        process_args_add(&operation, executablename[0] != 0 ? executablename : "barrel");
        process_args_add(&operation, operations[i]);
        status = run_process(&operation, directory);
    }

    if (status != 0)
        LOGERROR("Unable to build library '%s'", name);

    free(directory);
    return status;
}

// libraries are installed using their project name, which can be different from the name used in this project
static int cmd_build_link_library(process_args* args, const char* name)
{
    toml_section cfg = TOML_SECTION_EMPTY;
    char* path = strdup(stringf(".build/%s/barproject.toml", name));
    int opened = open_project_file_from(&cfg, path);
    free(path);
    if (!opened)
    {
        LOGERROR("Cannot find project file of library '%s'", name);
        return 0;
    }

    const char* project_name = NULL;
    int is_library = 0;
    int valid = get_project_name(&cfg, &project_name) && get_project_is_library(&cfg, &is_library);
    if (valid && !is_library)
    {
        LOGERROR("'%s' is not a library", name);
        valid = 0;
    }

    if (valid)
    {
        process_args_add(args, "-l");
        process_args_add(args, project_name);
    }

    toml_section_dispose(&cfg);
    return valid;
}

static int cmd_build_create_defines_file(toml_section* section)
{
    FILE* defines_file = fopen(".build/defines.bar", "wb+");
    if (!defines_file)
    {
        LOGERROR("Cannot create '.build/defines.bar'");
        return 0;
    }

    fprintf(defines_file, "# AUTOMATICALLY GENERATED FILE\n");
    fprintf(defines_file, "# ANY MANUAL MODIFICATIONS WILL BE DISCARDED\n\n");

    int valid = 1;
    FOREACH_PROPERTY(define, section, {
        if (!is_valid_name(define->name))
        {
            LOGERROR("Invalid define name '%s'", define->name);
            valid = 0;
            continue;
        }

        fprintf(defines_file, "+define %s", define->name);
        if (define->type == TOML_PROPERTY_TYPE_STRING || define->type == TOML_PROPERTY_TYPE_UNKNOWN)
        {
            // defines without a value are saved as empty strings
            const char* value = define->value.stringValue;
            if (value != NULL && value[0] != 0)
            {
                fputs(" \"", defines_file);
                for (size_t i = 0; value[i] != 0; i++)
                {
                    if (value[i] == '"' || value[i] == '\\')
                        fputc('\\', defines_file);
                    fputc(value[i], defines_file);
                }
                fputc('"', defines_file);
            }
        }
        else
        {
            char* value = (char*)get_property_value_string(define);
            fprintf(defines_file, " %s", value);
            free(value);
        }
        fputc('\n', defines_file);
    });

    fclose(defines_file);
    return valid;
}

static int cmd_build_is_source_file(const char* path)
{
    const char* name = path;
    for (const char* c = path; *c != 0; c++)
        if (*c == '/' || *c == OS_DELIMITER)
            name = c + 1;

    if (name[0] == '.') // hidden files, some editors use those for backups and locks
        return 0;

    size_t length = strlen(name);
    return length > 4 && (strcmp(name + length - 4, ".bar") == 0 || strcmp(name + length - 4, ".bgs") == 0);
}

static int cmd_build_add_source_files(process_args* args)
{
    baranium_string_list files = baranium_file_util_get_directory_contents("src", BARANIUM_FILE_UTIL_FILTER_MASK_ALL_FILES);
    int count = 0;
    for (size_t i = 0; i < files.count; i++)
    {
        if (!cmd_build_is_source_file(files.strings[i]))
            continue;

        size_t length = strlen(files.strings[i]) + sizeof("src/");
        char* path = malloc(length);
        snprintf(path, length, "src/%s", files.strings[i]);
        process_args_add(args, path);
        free(path);
        count++;
    }
    baranium_string_list_dispose(&files);

    if (count == 0)
        LOGERROR("No baranium source files found in 'src'");
    return count != 0;
}

static int cmd_build_run_prebuild_commands(toml_section* cfg)
{
    toml_property* property = toml_section_get(cfg, "build.prebuild_commands");
    if (property == NULL)
        return 0;

    int valid = property->type == TOML_PROPERTY_TYPE_ARRAY;
    for (int i = 0; valid && i < property->arrayLength; i++)
        valid = property->value.arrayValue[i].type == TOML_PROPERTY_TYPE_STRING;

    if (!valid)
    {
        LOGERROR("Invalid project file, 'build.prebuild_commands' has to be a list of strings");
        return 1;
    }

    for (int i = 0; i < property->arrayLength; i++)
    {
        const char* command = property->value.arrayValue[i].value.stringValue;
        int status = run_command(command);
        if (status != 0)
        {
            LOGERROR("Prebuild command '%s' failed with code %d", command, status);
            return status;
        }
    }

    return 0;
}

static int cmd_build_compile(toml_section* cfg)
{
    const char* project_name = NULL;
    const char* output_directory = NULL;
    const char* includedir = NULL;
    int is_library = 0;
    if (!get_project_name(cfg, &project_name) || !get_project_is_library(cfg, &is_library) ||
        !get_string_property(cfg, "build.output", "bin", &output_directory) ||
        !get_string_property(cfg, "build.include", "src", &includedir))
        return 1;

    if (!create_directories(output_directory))
    {
        LOGERROR("Cannot create output directory '%s'", output_directory);
        return 1;
    }

    if (!cmd_build_create_defines_file(toml_section_get_section(cfg, "defines")))
        return 1;

    process_args args = {NULL, 0};
    char* compiler = get_executable_path("barc");
    process_args_add(&args, compiler);
    free(compiler);

    size_t length = strlen(output_directory) + strlen(project_name) + 2;
    char* output = malloc(length);
    snprintf(output, length, "%s%c%s", output_directory, OS_DELIMITER, project_name);
    process_args_add(&args, "-d");
    process_args_add(&args, "-o");
    process_args_add(&args, output);
    free(output);

    process_args_add(&args, "-i");
    process_args_add(&args, includedir);
    if (is_library)
        process_args_add(&args, "-e");

    int valid = 1;
    toml_section* libraries = toml_section_get_section(cfg, "libraries");
    FOREACH_PROPERTY(library, libraries, {
        valid = valid && cmd_build_link_library(&args, library->name);
    });

    process_args_add(&args, ".build/defines.bar");
    if (!valid || !cmd_build_add_source_files(&args))
    {
        process_args_dispose(&args);
        return 1;
    }

    return run_process(&args, NULL);
}

cmd_args_t cmd_build(cmd_args_t* userparam)
{
    cmd_args_t args = *userparam;
    toml_section cfg = TOML_SECTION_EMPTY;
    if (!open_project_file(&cfg))
    {
        LOGERROR("Cannot find project file in current directory");
        return project_manager_operation_failed();
    }

    const char* project_name = NULL;
    if (!get_project_name(&cfg, &project_name))
    {
        toml_section_dispose(&cfg);
        return project_manager_operation_failed();
    }

    int status = 0;
    if (!create_directories(".build/library-bin"))
    {
        LOGERROR("Cannot create directory '.build'");
        status = 1;
    }

    if (status == 0)
        status = cmd_build_run_prebuild_commands(&cfg);

    toml_section* libraries = toml_section_get_section(&cfg, "libraries");
    FOREACH_PROPERTY(library, libraries, {
        if (status == 0)
            status = cmd_build_library(library);
    });

    if (status == 0)
        status = cmd_build_compile(&cfg);

    project_manager_status = status;
    toml_section_dispose(&cfg);
    return args;
}
