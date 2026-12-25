#include "cw_vector.h"
#include <string.h>

CW_Exception cw_vector_raw_reserve(void** data, size_t* capacity, size_t new_cap, size_t elem_size) {
    CW_DEBUG(data != NULL && capacity != NULL && elem_size != 0);
    if (*capacity >= new_cap) {
        return CW_OK;
    }
    if (new_cap > PTRDIFF_MAX / elem_size) {
        return CW_LENGTH_ERROR;
    }
    void* new_data = realloc(*data, new_cap * elem_size);
    if (new_data == NULL) {
        return CW_BAD_ALLOC;
    }
    *data = new_data;
    *capacity = new_cap;
    return CW_OK;
}

CW_Exception cw_vector_raw_push_back(void** data, size_t* size, size_t* capacity, size_t elem_size, const void* value) {
    CW_DEBUG(data != NULL && size != NULL && capacity != NULL && elem_size != 0 && value != NULL);
    if (*size >= *capacity) {
        void* staged = malloc(elem_size);
        if (staged == NULL) {
            return CW_BAD_ALLOC;
        }
        memcpy(staged, value, elem_size);
        size_t new_cap = *size + 1;
        CW_Exception e = cw_vector_raw_reserve(data, capacity, new_cap + new_cap / 2, elem_size);
        if (e != CW_OK) {
            e = cw_vector_raw_reserve(data, capacity, new_cap, elem_size);
            if (e != CW_OK) {
                free(staged);
                return e;
            }
        }
        memcpy((uint8_t*)*data + *size * elem_size, staged, elem_size);
        *size += 1;
        free(staged);
        return CW_OK;
    }
    memcpy((uint8_t*)*data + *size * elem_size, value, elem_size);
    *size += 1;
    return CW_OK;
}