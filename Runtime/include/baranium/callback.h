#ifndef __BARANIUM__CALLBACK_H_
#define __BARANIUM__CALLBACK_H_ 1

#ifdef __cplusplus
extern "C" {
#endif

#include <baranium/backend/dynlibloader.h>
#include <baranium/variable.h>
#include <baranium/defines.h>

#ifdef BARANIUM_DYNLIB_EXPORT
#   define baranium_get_runtime baranium_get_runtime_dynlib
#   define baranium_variable_get_size_of_type baranium_variable_get_size_of_type_dynlib
#   define baranium_compiled_variable_push_to_stack baranium_compiled_variable_push_to_stack_dynlib
#   define baranium_compiled_variable_convert_to_type baranium_compiled_variable_convert_to_type_dynlib
#else
#   define baranium_get_runtime baranium_get_runtime
#   define baranium_variable_get_size_of_type baranium_variable_get_size_of_type
#   define baranium_compiled_variable_push_to_stack baranium_compiled_variable_push_to_stack
#   define baranium_compiled_variable_convert_to_type baranium_compiled_variable_convert_to_type
#endif

#define BARANIUM_CALLBACK_ADD(name, numParams) baranium_callback_add(baranium_get_id_of_name(#name), baranium_callback_##name , numParams)

#define BARANIUM_CALLBACK_DEFINE(name) void baranium_callback_##name (baranium_callback_data_list_t* data)

#define BARANIUM_CALLBACK_INIT(expectedVariableMinimum, expectedVariableMaximum) \
    assert((data != NULL)); \
    baranium_value_t* dataptr = data->data; \
    baranium_variable_type_t* datatypes = data->types; \
    int count = data->count; \
    assert(count <= expectedVariableMaximum && count >= expectedVariableMinimum); \
    if (expectedVariableMinimum != 0) assert((dataptr != NULL) && (datatypes != NULL))

#define BARANIUM_CALLBACK_GET_VARIABLE(name, target_type, param_index) \
    baranium_compiled_variable name = {{0},0,{0},0,0}; \
    if (param_index >= 0 && param_index < count && datatypes[count-1-param_index] != BARANIUM_VARIABLE_TYPE_VOID && datatypes[count-1-param_index] != BARANIUM_VARIABLE_TYPE_INVALID) \
    {\
        size_t dataSize = baranium_variable_get_size_of_type(datatypes[count-1-param_index]); \
        name = (baranium_compiled_variable){.type_inherits={0}, .type=datatypes[count-1-param_index], .value=dataptr[count-1-param_index], .array_size=0, .size=dataSize}; \
        if (dataSize == (size_t)-1) \
            name.size = strlen((const char*)dataptr[count-1-param_index].ptr); \
        baranium_compiled_variable_convert_to_type(&name, target_type); \
        dataptr[count-1-param_index] = name.value; \
        datatypes[count-1-param_index] = name.type; \
    }

#define BARANIUM_CALLBACK_GET_VARIABLE_VALUE(type_def, name, defaultvalue, target_type, param_index) \
    type_def name = defaultvalue; \
    baranium_compiled_variable variable_##name = {{0},0,{0},0,0}; \
    if (param_index >= 0 && param_index < count && datatypes[count-1-param_index] != BARANIUM_VARIABLE_TYPE_VOID && datatypes[count-1-param_index] != BARANIUM_VARIABLE_TYPE_INVALID) \
    {\
        size_t dataSize = baranium_variable_get_size_of_type(datatypes[count-1-param_index]); \
        variable_##name = (baranium_compiled_variable){.type_inherits={0}, .type=datatypes[count-1-param_index], .value=dataptr[count-1-param_index], .array_size=0, .size=dataSize}; \
        if (dataSize == (size_t)-1) \
            variable_##name.size = strlen((const char*)dataptr[count-1-param_index].ptr); \
        baranium_compiled_variable_convert_to_type(&variable_##name, target_type); \
        dataptr[count-1-param_index] = variable_##name.value; \
        datatypes[count-1-param_index] = variable_##name.type; \
        if (variable_##name.type == BARANIUM_VARIABLE_TYPE_STRING) \
            name = (type_def)(uintptr_t)variable_##name.value.ptr;\
        else if (variable_##name.type == BARANIUM_VARIABLE_TYPE_FLOAT) \
            name = *(type_def*)&variable_##name.value.numfloat; \
        else \
            name = *(type_def*)&variable_##name.value.num64;\
    }

#define BARANIUM_CALLBACK_RETURN_VARIABLE(name) baranium_compiled_variable_push_to_stack(baranium_get_runtime()->cpu, &name)

typedef struct baranium_callback_data_list_t
{
    baranium_value_t* data;
    baranium_variable_type_t* types;
    int count;
} baranium_callback_data_list_t;

typedef void(*baranium_callback_t)(baranium_callback_data_list_t* callbackdata);

typedef struct baranium_callback_list_entry
{
    struct baranium_callback_list_entry* prev;
    index_t id;
    int parameter_count;
    baranium_callback_t callback;
    struct baranium_callback_list_entry* next;
} baranium_callback_list_entry;

typedef struct baranium_callback_list
{
    baranium_callback_list_entry* start;
    baranium_callback_list_entry* end;
    size_t count;
} baranium_callback_list;

typedef void(*internal_operation_t)(index_t id);

/**
 * @brief Set internal operation callbacks
 */
BARANIUMAPI void baranium_callback_set_internal_operations(internal_operation_t instantiateCB, internal_operation_t deleteCB, internal_operation_t attachCB, internal_operation_t detachCB);

/**
 * @brief Create a new callback list
 */
BARANIUMAPI baranium_callback_list* baranium_callback_list_init(void);

/**
 * @brief Dispose a callback list
 *
 * @param list The list that will be disposed
 */
BARANIUMAPI void baranium_callback_list_dispose(baranium_callback_list* list);

/**
 * @brief Add a callback to a C function
 *
 * @param id Callback ID
 * @param cb Callback pointer
 * @param numParams Number of parameters
 */
BARANIUMAPI void baranium_callback_add(index_t id, baranium_callback_t cb, int numParams);

/**
 * @brief Find a callback entry
 *
 * @param id Callback ID
 *
 * @returns The list entry of the callback
 */
BARANIUMAPI baranium_callback_list_entry* baranium_callback_find_by_id(index_t id);

/**
 * @brief Find a callback entry
 *
 * @param cb Callback pointer
 *
 * @returns The list entry of the callback
 */
BARANIUMAPI baranium_callback_list_entry* baranium_callback_find_by_cb_ptr(baranium_callback_t cb);

/**
 * @brief Remove a callback
 *
 * @param id Callback ID
 */
BARANIUMAPI void baranium_callback_remove_by_id(index_t id);

/**
 * @brief Remove a callback
 *
 * @param cb Callback pointer
 */
BARANIUMAPI void baranium_callback_remove_by_cb_ptr(baranium_callback_t cb);

#ifdef __cplusplus
}
#endif

#endif
