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

static char* cmd_install_join_path(const char* directory, const char* file)
{
    size_t length = strlen(directory) + strlen(file) + 2;
    char* result = malloc(length);
    snprintf(result, length, "%s%c%s", directory, OS_DELIMITER, file);
    return result;
}

static int cmd_install_copy_file(const char* source_directory, const char* target_directory, const char* path)
{
    char* input = cmd_install_join_path(source_directory, path);
    char* output = cmd_install_join_path(target_directory, path);
    LOGINFO("Copying file '%s' to '%s'", input, output);

    int status = create_parent_directories(output) ? copy(input, output) : 1;
    if (status == -1)
        LOGERROR("Cannot read file '%s'", input);
    else if (status != 0)
        LOGERROR("Cannot create output file '%s'", output);

    free(input);
    free(output);
    return status == 0;
}

static int cmd_install_copy_library(const char* project_name, const char* source_directory, const char* target_directory)
{
    char* library = cmd_install_join_path(source_directory, project_name);
    FILE* file = fopen(library, "rb");
    free(library);
    if (file == NULL)
    {
        LOGERROR("Cannot find built files for library '%s' in '%s', it has to be built first", project_name, source_directory);
        return 0;
    }
    fclose(file);

    if (!create_directories(target_directory))
    {
        LOGERROR("Cannot create directory '%s'", target_directory);
        return 0;
    }

    baranium_string_list files = baranium_file_util_get_directory_contents(source_directory, BARANIUM_FILE_UTIL_FILTER_MASK_ALL_FILES);
    int success = 1;
    for (size_t i = 0; success && i < files.count; i++)
        success = cmd_install_copy_file(source_directory, target_directory, files.strings[i]);
    baranium_string_list_dispose(&files);
    return success;
}

cmd_args_t cmd_install(cmd_args_t* userparam)
{
    cmd_args_t args = *userparam;
    toml_section cfg = TOML_SECTION_EMPTY;
    if (!open_project_file(&cfg))
    {
        LOGERROR("Cannot find project file in current directory");
        return project_manager_operation_failed();
    }

    const char* project_name = NULL;
    const char* output_directory = NULL;
    int is_library = 0;
    if (!get_project_name(&cfg, &project_name) || !get_project_is_library(&cfg, &is_library) ||
        !get_string_property(&cfg, "build.output", "bin", &output_directory))
    {
        toml_section_dispose(&cfg);
        return project_manager_operation_failed();
    }

    if (!is_library)
    {
        LOGWARNING("Project '%s' is not a library, skipping installation.", project_name);
        toml_section_dispose(&cfg);
        return args;
    }

    char* target_directory = get_library_install_directory();
    if (target_directory == NULL)
    {
        LOGERROR("Cannot find the directory libraries are installed to");
        toml_section_dispose(&cfg);
        return project_manager_operation_failed();
    }

    if (cmd_install_copy_library(project_name, output_directory, target_directory))
        LOGINFO("successfully installed library '%s' to '%s'", project_name, target_directory);
    else
        args = project_manager_operation_failed();

    free(target_directory);
    toml_section_dispose(&cfg);
    return args;
}
