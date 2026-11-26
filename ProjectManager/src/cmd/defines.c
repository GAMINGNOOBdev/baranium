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

static cmd_args_t cmd_define_add(cmd_args_t args, toml_section* cfg)
{
    if (args.count < 1)
    {
        LOGERROR("Please specify define name and value (optional)");
        return project_manager_operation_failed();
    }

    const char* name = args.values[0];
    const char* value = args.count > 1 ? args.values[1] : "";
    if (!is_valid_name(name))
    {
        LOGERROR("Invalid define name '%s'", name);
        return project_manager_operation_failed();
    }
    if (!is_valid_value(value))
    {
        LOGERROR("Invalid value for define '%s', it must not have multiple lines", name);
        return project_manager_operation_failed();
    }

    toml_property* define_property = toml_section_add_property(cfg, stringf("defines.%s", name));
    if (define_property == NULL)
    {
        LOGERROR("Cannot add define '%s'", name);
        return project_manager_operation_failed();
    }
    toml_property_set_value_from_string(define_property, value);

    if (!save_project_file(cfg))
    {
        LOGERROR("Cannot save project file");
        return project_manager_operation_failed();
    }

    LOGINFO("Added define '%s'", name);
    int used = args.count > 1 ? 2 : 1;
    return (cmd_args_t){args.count-used, args.values+used};
}

static cmd_args_t cmd_define_remove(cmd_args_t args, toml_section* cfg)
{
    if (args.count < 1)
    {
        LOGERROR("Please specify define name");
        return project_manager_operation_failed();
    }

    const char* name = args.values[0];
    if (!is_valid_name(name) || !toml_section_has_property(cfg, stringf("defines.%s", name)))
    {
        LOGERROR("Define '%s' was not found", name);
        return project_manager_operation_failed();
    }

    toml_section_remove_property(cfg, stringf("defines.%s", name));
    if (!save_project_file(cfg))
    {
        LOGERROR("Cannot save project file");
        return project_manager_operation_failed();
    }

    LOGINFO("Removed define '%s'", name);
    return (cmd_args_t){args.count-1, args.values+1};
}

static void cmd_define_list(toml_section* cfg)
{
    toml_section* section = toml_section_get_section(cfg, "defines");
    if (section)
        LOGINFO("Current defines:");

    FOREACH_PROPERTY(define, section, {
        const char* value = get_property_value_string(define);
        LOGINFO("'%s' = %s", define->name, value);
        free((void*)value);
    });
}

cmd_args_t cmd_defines(cmd_args_t* userparam)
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
        cmd_define_list(&cfg);
        toml_section_dispose(&cfg);
        return args;
    }

    const char* command = args.values[0];
    cmd_args_t endargs = (cmd_args_t){args.count-1, args.values+1};
    if (strcmp(command, "add") == 0)
        endargs = cmd_define_add(endargs, &cfg);
    else if (strcmp(command, "remove") == 0)
        endargs = cmd_define_remove(endargs, &cfg);
    else
    {
        LOGERROR("Invalid command '%s'", command);
        endargs = project_manager_operation_failed();
    }

    if (project_manager_status == 0)
        cmd_define_list(&cfg);
    toml_section_dispose(&cfg);
    return endargs;
}
