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

cmd_args_t cmd_run(cmd_args_t* userparam)
{
    cmd_args_t endargs = *userparam;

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

    if (is_library)
    {
        LOGERROR("Project '%s' is a library and cannot be run", project_name);
        toml_section_dispose(&cfg);
        return project_manager_operation_failed();
    }

    // anything that isn't an operation is meant for the program
    if (endargs.count > 0 && project_manager_operation_get(endargs.values[0]) == NULL)
    {
        LOGWARNING("Running with command line arguments is currently unsupported");
        ///
        /// TODO: --- implement ---
        ///
        endargs = EMPTY_CMD_ARGS;
    }

    process_args args = {NULL, 0};
    char* runtime = get_executable_path("bar");
    process_args_add(&args, runtime);
    free(runtime);

    size_t length = strlen(output_directory) + strlen(project_name) + 2;
    char* program = malloc(length);
    snprintf(program, length, "%s%c%s", output_directory, OS_DELIMITER, project_name);
    process_args_add(&args, program);
    free(program);

    project_manager_status = run_process(&args, NULL);

    toml_section_dispose(&cfg);
    return endargs;
}
