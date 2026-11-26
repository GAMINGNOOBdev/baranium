#ifndef __UTIL_H_
#define __UTIL_H_ 1

#include <toml.h>

/**
 * @brief Name of the current executable
 */
extern const char* executablename;

char* get_executable_working_directory(void);

/**
 * @brief Get the current working directory
 */
char* get_current_working_directory(void);

/**
 * @brief Open a project file from a specific path
 *
 * @param file Project file output
 * @param path Path to file
 * @returns 1 on success, 0 on failure
 */
int open_project_file_from(toml_section* file, const char* path);

/**
 * @brief Open a project file from the current working directory
 *
 * @param file Project file output
 * @returns 1 on success, 0 on failure
 */
int open_project_file(toml_section* file);

/**
 * @brief Save a project file to the current working directory
 *
 * @param file Project file output
 * @returns 1 on success, 0 on failure
 */
int save_project_file(toml_section* file);

/**
 * @brief Open a project file from a specific path
 *
 * @param file Project file output
 * @param path Path to file
 * @returns 1 on success, 0 on failure
 */
int copy(const char* input, const char* output);

/**
 * @brief Open a project file from a specific path
 *
 * @param file Project file output
 * @param path Path to file
 * @returns 1 on success, 0 on failure
 */
const char* get_property_value_string(toml_property* property);

/**
 * @brief Get the path of an executable which is inside the same directory as this one
 *
 * @note Returned string has to be freed
 *
 * @param name Name of the executable
 * @returns The path
 */
char* get_executable_path(const char* name);

/**
 * @brief Get the directory libraries are installed to
 *
 * @note Returned string has to be freed
 *
 * @returns The path, NULL if unknown
 */
char* get_library_install_directory(void);

/**
 * @brief Get a string out of the project file
 *
 * @param cfg Project file
 * @param name Full property name
 * @param default_value Value if the property doesn't exist
 * @param output Output string, belongs to the project file
 * @returns 1 on success, 0 if the property isn't a string (which gets logged)
 */
int get_string_property(toml_section* cfg, const char* name, const char* default_value, const char** output);

/**
 * @brief Get the name of the project (and check it)
 *
 * @param cfg Project file
 * @param output Output string, belongs to the project file
 * @returns 1 on success, 0 if there is no valid name (which gets logged)
 */
int get_project_name(toml_section* cfg, const char** output);

/**
 * @brief Get whether the project is a library
 *
 * @param cfg Project file
 * @param output Output, 1 if it is a library
 * @returns 1 on success, 0 if the value is invalid (which gets logged)
 */
int get_project_is_library(toml_section* cfg, int* output);

/**
 * @brief Check if a name can be used for libraries and defines (letters, digits, '_' and '-')
 *
 * @param name Name
 * @returns 1 if it can, 0 if not
 */
int is_valid_name(const char* name);

/**
 * @brief Check if a string can be saved inside the project file
 *
 * @param value String
 * @returns 1 if it can, 0 if not
 */
int is_valid_value(const char* value);

/**
 * @brief Create a directory including all of its parents
 *
 * @param path Path
 * @returns 1 if it exists afterwards, 0 if not
 */
int create_directories(const char* path);

/**
 * @brief Create the directory a file is going to be inside of
 *
 * @param path Path of the file
 * @returns 1 if it exists afterwards, 0 if not
 */
int create_parent_directories(const char* path);

/**
 * @brief Arguments of a process, the first one is the executable
 */
typedef struct process_args
{
    char** values;
    size_t count;
} process_args;

/**
 * @brief Add an argument
 *
 * @param args Arguments
 * @param value The argument, will be copied
 */
void process_args_add(process_args* args, const char* value);

/**
 * @brief Dispose all arguments
 *
 * @param args Arguments
 */
void process_args_dispose(process_args* args);

/**
 * @brief Run a process and wait for it to finish
 *
 * @note There is no shell involved, so arguments can contain anything. The arguments will be disposed.
 *
 * @param args Arguments, the first one is the executable
 * @param directory Working directory, NULL for the current one
 * @returns The exit code of the process, 0 means success
 */
int run_process(process_args* args, const char* directory);

/**
 * @brief Run a shell command and wait for it to finish
 *
 * @note Never use this with values that are not meant to be commands
 *
 * @param command The command
 * @returns The exit code of the command, 0 means success
 */
int run_command(const char* command);

#endif
