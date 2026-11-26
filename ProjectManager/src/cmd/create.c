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

cmd_args_t cmd_create(cmd_args_t* userparam)
{
    cmd_args_t args = *userparam;
    if (args.count <= 0)
    {
        LOGERROR("No project name given for `create` command");
        LOGINFO("Missing arguments: <project name> [path]");
        return project_manager_operation_failed();
    }

    const char* project_name = args.values[0];
    const char* target = args.count > 1 ? args.values[1] : project_name;
    if (!is_valid_value(project_name) || project_name[0] == 0 || strchr(project_name, '/') != NULL || strchr(project_name, OS_DELIMITER) != NULL)
    {
        LOGERROR("Invalid project name '%s', use the second argument to specify a path", project_name);
        return project_manager_operation_failed();
    }

    size_t length = strlen(target) + sizeof("/barproject.toml");
    char* project_file = malloc(length);
    char* source_directory = malloc(length);
    snprintf(project_file, length, "%s/barproject.toml", target);
    snprintf(source_directory, length, "%s/src", target);

    FILE* toml_file = fopen(project_file, "r");
    if (toml_file != NULL)
    {
        fclose(toml_file);
        LOGERROR("Already existing project file in '%s', can't create project", target);
        goto failed;
    }

    if (!create_directories(source_directory))
    {
        LOGERROR("Cannot create directory '%s'", source_directory);
        goto failed;
    }

    toml_file = fopen(project_file, "wb+");
    if (toml_file == NULL)
    {
        LOGERROR("Cannot create project file '%s'", project_file);
        goto failed;
    }

    toml_section cfg = TOML_SECTION_EMPTY;
    toml_section_add_section(&cfg, "libraries");
    toml_section_add_section(&cfg, "defines");
    toml_section_add_section(&cfg, "build");
    toml_property* project_name_property = toml_section_add_property(&cfg, "build.project_name");
    toml_property_set_string(project_name_property, project_name);
    toml_section_save(&cfg, toml_file, NULL);
    toml_section_dispose(&cfg);
    fclose(toml_file);

    LOGINFO("Successfully created project '%s' at '%s'", project_name, target);
    free(project_file);
    free(source_directory);
    return EMPTY_CMD_ARGS; // realistically nothing else should be after creating a project since the user is literally not inside the just now created project

failed:
    free(project_file);
    free(source_directory);
    return project_manager_operation_failed();
}
