#include <baranium/file_util.h>
#include <baranium/logging.h>
#include <operations.h>
#include <commands.h>
#include <string.h>
#include <stdlib.h>
#include <toml.h>
#include <util.h>

#if BARANIUM_PLATFORM == BARANIUM_PLATFORM_WINDOWS
#   define OS_DELIMITER '\\'
#else
#   define OS_DELIMITER '/'
#endif

static cmd_args_t cmd_library_add(cmd_args_t args, toml_section* cfg)
{
    if (args.count < 2)
    {
        LOGERROR("Please specify library name and git link");
        return project_manager_operation_failed();
    }

    const char* name = args.values[0];
    const char* source = args.values[1];
    if (!is_valid_name(name))
    {
        LOGERROR("Invalid library name '%s'", name);
        return project_manager_operation_failed();
    }
    if (source[0] == 0 || !is_valid_value(source))
    {
        LOGERROR("Invalid source");
        return project_manager_operation_failed();
    }

    toml_property* library_property = toml_section_add_property(cfg, stringf("libraries.%s", name));
    if (library_property == NULL)
    {
        LOGERROR("Cannot add library '%s'", name);
        return project_manager_operation_failed();
    }
    toml_property_set_string(library_property, source);

    if (!save_project_file(cfg))
    {
        LOGERROR("Cannot save project file");
        return project_manager_operation_failed();
    }

    LOGINFO("Added library '%s' at remote '%s'", name, source);
    return (cmd_args_t){args.count-2, args.values+2};
}

static cmd_args_t cmd_library_remove(cmd_args_t args, toml_section* cfg)
{
    if (args.count < 1)
    {
        LOGERROR("Please specify library name");
        return project_manager_operation_failed();
    }

    const char* name = args.values[0];
    if (!is_valid_name(name) || !toml_section_has_property(cfg, stringf("libraries.%s", name)))
    {
        LOGERROR("Library '%s' was not found", name);
        return project_manager_operation_failed();
    }

    toml_section_remove_property(cfg, stringf("libraries.%s", name));
    if (!save_project_file(cfg))
    {
        LOGERROR("Cannot save project file");
        return project_manager_operation_failed();
    }

    LOGINFO("Removed library '%s'", name);
    return (cmd_args_t){args.count-1, args.values+1};
}

static void cmd_library_list(toml_section* cfg)
{
    toml_section* section = toml_section_get_section(cfg, "libraries");
    if (section)
        LOGINFO("Current libraries:");

    FOREACH_PROPERTY(library, section, {
        const char* value = get_property_value_string(library);
        LOGINFO("'%s' at %s", library->name, value);
        free((void*)value);
    });
}

cmd_args_t cmd_library(cmd_args_t* userparam)
{
    cmd_args_t args = *userparam;
    toml_section cfg = TOML_SECTION_EMPTY;
    if (!open_project_file(&cfg))
    {
        LOGERROR("Cannot find project file in current directory");
        return project_manager_operation_failed();
    }

    if (args.count <= 0)
    {
        LOGINFO("Specify what to do, aka `add` or `remove`");
        cmd_library_list(&cfg);
        toml_section_dispose(&cfg);
        return args;
    }

    const char* command = args.values[0];
    cmd_args_t endargs = (cmd_args_t){args.count-1, args.values+1};
    if (strcmp(command, "add") == 0)
        endargs = cmd_library_add(endargs, &cfg);
    else if (strcmp(command, "remove") == 0)
        endargs = cmd_library_remove(endargs, &cfg);
    else
    {
        LOGERROR("Invalid command '%s'", command);
        endargs = project_manager_operation_failed();
    }

    if (project_manager_status == 0)
        cmd_library_list(&cfg);
    toml_section_dispose(&cfg);
    return endargs;
}
