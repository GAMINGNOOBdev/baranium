#include "toml.h"
#include <baranium/file_util.h>
#include <baranium/logging.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <util.h>

#if BARANIUM_PLATFORM == BARANIUM_PLATFORM_WINDOWS
#   include <Windows.h>
#   include <process.h>
#   include <direct.h>
#   undef max
#   undef min
#   define OS_DELIMITER '\\'
#else
#   include <sys/stat.h>
#   include <sys/wait.h>
#   include <unistd.h>
#   include <errno.h>
#   define OS_DELIMITER '/'
#endif

char* get_executable_working_directory(void)
{
    static char result[0x1000];

    #if BARANIUM_PLATFORM == BARANIUM_PLATFORM_WINDOWS
        DWORD status = GetModuleFileNameA(NULL, &result[0], 0x1000);
        if (status == ERROR)
            return "";
    #else
        if (readlink("/proc/self/exe", result, sizeof(result) - 1) == -1)
            return "";
    #endif

    return result;
}

char* get_current_working_directory(void)
{
    static char cwd[0x1000];
    static int cwd_fetched = 0;

    if (cwd_fetched)
        return cwd;

    #if BARANIUM_PLATFORM == BARANIUM_PLATFORM_WINDOWS
    DWORD status = GetCurrentDirectoryA(0x1000, cwd);
    if (status == 0)
        return "";
    #else
    if (getcwd(cwd, 0x1000) == NULL)
        return "";
    #endif

    cwd_fetched = 1;
    return cwd;
}

int open_project_file_from(toml_section* file, const char* path)
{
    FILE* toml_file = fopen(path, "r");
    if (toml_file == NULL)
        return 0;

    *file = toml_file_open(toml_file);
    fclose(toml_file);
    return 1;
}

int open_project_file(toml_section* file)
{
    char* cwd = get_current_working_directory();
    FILE* toml_file = fopen(stringf("%s/barproject.toml", cwd), "r");
    if (toml_file == NULL)
        return 0;

    *file = toml_file_open(toml_file);
    fclose(toml_file);
    return 1;
}

int save_project_file(toml_section* file)
{
    char* cwd = get_current_working_directory();
    FILE* toml_file = fopen(stringf("%s/barproject.toml", cwd), "wb+");
    if (toml_file == NULL)
        return 0;

    toml_section_save(file, toml_file, NULL);
    fclose(toml_file);
    return 1;
}

int copy(const char* input, const char* output)
{
    if (!output || !input)
        return 0;

    FILE* inputfile = fopen(input, "r");
    if (!inputfile)
        return -1;

    FILE* outputfile = fopen(output, "wb+");
    if (!outputfile)
    {
        fclose(inputfile);
        return 1;
    }
    uint8_t buffer[BUFSIZ];
    size_t read, write;
    int status = 0;

    while (!feof(inputfile) && !ferror(inputfile))
    {
        read = fread(buffer, sizeof(uint8_t), BUFSIZ, inputfile);
        if (!read)
            continue;

        write = fwrite(buffer, sizeof(uint8_t), read, outputfile);
        if (write != read)
        {
            status = 1;
            break;
        }
    }

    fclose(inputfile);
    if (fclose(outputfile) != 0)
        status = 1;
    return status;
}

const char* get_property_value_string(toml_property* property)
{
    if (property == NULL)
        return strdup("default");

    char result[0x1000] = {0};
    toml_property_as_str(property, result, 0x1000);
    return strdup(result);
}

// turn the status of a finished process into an exit code
static int get_exit_code(int status)
{
    #if BARANIUM_PLATFORM != BARANIUM_PLATFORM_WINDOWS
        if (WIFSIGNALED(status))
            return 128 + WTERMSIG(status); // same as what a shell would return

        return WEXITSTATUS(status);
    #else
        return status;
    #endif
}

static int is_path_separator(char c)
{
    return c == '/' || c == OS_DELIMITER;
}

// index of the last path separator, -1 if there is none
static long last_path_separator(const char* path)
{
    long index = -1;
    for (long i = 0; path[i] != 0; i++)
        if (is_path_separator(path[i]))
            index = i;

    return index;
}

char* get_executable_path(const char* name)
{
    long separator = last_path_separator(executablename);
    if (separator < 0) // unknown directory, let's hope that it can be found by its name
        return strdup(name);

    size_t length = (size_t)separator + 1 + strlen(name) + 1;
    char* result = malloc(length);
    snprintf(result, length, "%.*s%c%s", (int)separator, executablename, OS_DELIMITER, name);
    return result;
}

char* get_library_install_directory(void)
{
    char* path = strdup(executablename);
    for (int i = 0; i < 2; i++) // remove the name of the executable and then the directory it's in (should always be bin)
    {
        long separator = last_path_separator(path);
        if (separator < 0)
        {
            free(path);
            return NULL;
        }
        path[separator] = 0;
    }

    size_t length = strlen(path) + sizeof("/lib");
    char* result = malloc(length);
    snprintf(result, length, "%s%clib", path, OS_DELIMITER);
    free(path);
    return result;
}

int get_string_property(toml_section* cfg, const char* name, const char* default_value, const char** output)
{
    toml_property* property = toml_section_get(cfg, name);
    if (property == NULL)
    {
        *output = default_value;
        return 1;
    }

    if (property->type != TOML_PROPERTY_TYPE_STRING || property->value.stringValue == NULL || property->value.stringValue[0] == 0)
    {
        LOGERROR("Invalid project file, '%s' has to be a (non-empty) string", name);
        return 0;
    }

    *output = property->value.stringValue;
    return 1;
}

int get_project_name(toml_section* cfg, const char** output)
{
    if (!get_string_property(cfg, "build.project_name", NULL, output))
        return 0;

    if (*output == NULL)
    {
        LOGERROR("Invalid project file, missing 'project_name' property");
        return 0;
    }

    if (last_path_separator(*output) != -1)
    {
        LOGERROR("Invalid project name '%s', it must not be a path", *output);
        return 0;
    }

    return 1;
}

int get_project_is_library(toml_section* cfg, int* output)
{
    *output = 0;
    toml_property* property = toml_section_get(cfg, "build.library");
    if (property == NULL)
        return 1;

    if (property->type != TOML_PROPERTY_TYPE_BOOL)
    {
        LOGERROR("Invalid project file, 'build.library' has to be true or false");
        return 0;
    }

    *output = property->value.boolValue ? 1 : 0;
    return 1;
}

int is_valid_name(const char* name)
{
    if (name == NULL || name[0] == 0 || name[0] == '-')
        return 0;

    for (size_t i = 0; name[i] != 0; i++)
    {
        char c = name[i];
        if (!(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z') && !(c >= '0' && c <= '9') && c != '_' && c != '-')
            return 0;
    }

    return 1;
}

int is_valid_value(const char* value)
{
    return value != NULL && strchr(value, '\n') == NULL && strchr(value, '\r') == NULL;
}

int create_directories(const char* path)
{
    if (path == NULL || path[0] == 0)
        return 0;

    char* current = strdup(path);
    for (size_t i = 1; current[i] != 0; i++)
    {
        if (!is_path_separator(current[i]))
            continue;

        char separator = current[i];
        current[i] = 0;
        if (!baranium_file_util_directory_exists(current))
            baranium_file_util_create_directory(current);
        current[i] = separator;
    }

    if (!baranium_file_util_directory_exists(current))
        baranium_file_util_create_directory(current);

    int exists = baranium_file_util_directory_exists(current);
    free(current);
    return exists;
}

int create_parent_directories(const char* path)
{
    long separator = last_path_separator(path);
    if (separator <= 0) // current directory or root
        return 1;

    char* parent = strdup(path);
    parent[separator] = 0;
    int exists = create_directories(parent);
    free(parent);
    return exists;
}

void process_args_add(process_args* args, const char* value)
{
    args->values = realloc(args->values, sizeof(char*)*(args->count + 2));
    args->values[args->count] = strdup(value);
    args->count++;
    args->values[args->count] = NULL; // has to be at the end for the os
}

void process_args_dispose(process_args* args)
{
    for (size_t i = 0; i < args->count; i++)
        free(args->values[i]);

    free(args->values);
    args->values = NULL;
    args->count = 0;
}

#if BARANIUM_PLATFORM == BARANIUM_PLATFORM_WINDOWS
// windows passes all arguments as a single string, so they have to be quoted the way the c runtime splits them up again
static char* quote_argument(const char* argument)
{
    char* result = malloc(strlen(argument)*2 + 3);
    size_t length = 0;
    size_t backslashes = 0;
    result[length++] = '"';
    for (size_t i = 0; argument[i] != 0; i++)
    {
        if (argument[i] == '\\')
        {
            backslashes++;
            result[length++] = '\\';
            continue;
        }

        if (argument[i] == '"') // all backslashes in front of it have to be doubled and itself needs one
        {
            for (size_t j = 0; j < backslashes + 1; j++)
                result[length++] = '\\';
        }
        backslashes = 0;
        result[length++] = argument[i];
    }
    for (size_t j = 0; j < backslashes; j++)
        result[length++] = '\\';
    result[length++] = '"';
    result[length] = 0;
    return result;
}
#endif

int run_process(process_args* args, const char* directory)
{
    int exit_code = 1;
    fflush(NULL); // otherwise the output of the process might show up before our own

    #if BARANIUM_PLATFORM == BARANIUM_PLATFORM_WINDOWS
        char previous[0x1000];
        if (directory != NULL && (_getcwd(previous, sizeof(previous)) == NULL || _chdir(directory) != 0))
        {
            LOGERROR("Cannot enter directory '%s'", directory);
            process_args_dispose(args);
            return 1;
        }

        process_args quoted = {NULL, 0};
        for (size_t i = 0; i < args->count; i++)
        {
            char* argument = quote_argument(args->values[i]);
            process_args_add(&quoted, argument);
            free(argument);
        }

        intptr_t status = _spawnvp(_P_WAIT, args->values[0], (const char* const*)quoted.values);
        if (status == -1)
            LOGERROR("Cannot start '%s'", args->values[0]);
        else
            exit_code = get_exit_code((int)status);
        process_args_dispose(&quoted);

        if (directory != NULL && _chdir(previous) != 0)
            LOGERROR("Cannot enter directory '%s'", previous);
    #else
        pid_t process = fork();
        if (process == 0)
        {
            if (directory != NULL && chdir(directory) != 0)
            {
                fprintf(stderr, "Cannot enter directory '%s'\n", directory);
                _exit(127);
            }

            execvp(args->values[0], args->values);
            fprintf(stderr, "Cannot start '%s'\n", args->values[0]);
            _exit(127);
        }

        if (process == -1)
            LOGERROR("Cannot start '%s'", args->values[0]);
        else
        {
            int status = 0;
            pid_t waited;
            do
                waited = waitpid(process, &status, 0);
            while (waited == -1 && errno == EINTR);

            if (waited != -1)
                exit_code = get_exit_code(status);
        }
    #endif

    process_args_dispose(args);
    return exit_code;
}

int run_command(const char* command)
{
    if (command == NULL)
        return 1;

    fflush(NULL); // otherwise the output of the command might show up before our own

    int status = system(command);
    if (status == -1)
        return 1;

    return get_exit_code(status);
}
