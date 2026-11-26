#ifndef __OPERATIONS_H_
#define __OPERATIONS_H_ 1

typedef struct cmd_args_t
{
    int count;
    const char** values;
} cmd_args_t;

#define EMPTY_CMD_ARGS (cmd_args_t){0,NULL}

typedef cmd_args_t(*project_manager_operation_handle_t)(cmd_args_t* userparam);

typedef struct project_manager_operation
{
    const char* name;
    const char* description;
    project_manager_operation_handle_t handle;
} project_manager_operation;

/**
 * @brief Get the corresponding operation according to the user input
 *
 * @param name Name of the input operation
 * @returns Resulting operation pointer
 */
project_manager_operation* project_manager_operation_get(const char* name);

/**
 * @brief Mark the current operation as failed
 *
 * @returns Empty arguments
 */
cmd_args_t project_manager_operation_failed(void);

extern int project_manager_status;
extern int project_manager_operation_count;
extern project_manager_operation project_manager_operations[];

#endif
