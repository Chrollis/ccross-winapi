#pragma once
#include <stdint.h>
#include <stdlib.h>
#include "cw_exception.h"

/* UB:
 1. H##_pop_back(self), when self.size == 0
 2. H##_get*(self, pos), when pos >= self.size
 3. H##_at*(self, pos, out), when out == NULL
*/
#define VECTOR_DECLARE(T, V, H)                                          \
    typedef struct V {                                                   \
        T* data;                                                         \
        size_t size, capacity;                                           \
    } V;                                                                 \
                                                                         \
    V H##_ctor(void);                                                    \
    void H##_dtor(V* self);                                              \
    size_t H##_max_size(void);                                           \
    CW_Exception H##_reserve(V* self, size_t new_cap);                   \
    T* H##_get(V* self, size_t pos);                                     \
    const T* H##_get_const(const V* self, size_t pos);                   \
    CW_Exception H##_at(V* self, size_t pos, T** out);                   \
    CW_Exception H##_at_const(const V* self, size_t pos, const T** out); \
    CW_Exception H##_push_back(V* self, const T* value);                 \
    void H##_pop_back(V* self);                                          \
    bool H##_empty(const V* self);                                       \
    void H##_clear(V* self);

CW_Exception cw_vector_raw_reserve(void** data, size_t* capacity, size_t new_cap, size_t elem_size);
CW_Exception cw_vector_raw_push_back(void** data, size_t* size, size_t* capacity, size_t elem_size, const void* value);

#define VECTOR_IMPLEMENT(T, V, H)                                                                       \
    V H##_ctor(void) {                                                                                  \
        return (V){0};                                                                                  \
    }                                                                                                   \
    void H##_dtor(V* self) {                                                                            \
        CW_DEBUG(self != NULL);                                                                         \
        free(self->data);                                                                               \
        *self = (V){0};                                                                                 \
    }                                                                                                   \
    size_t H##_max_size(void) {                                                                         \
        return PTRDIFF_MAX / sizeof(T);                                                                 \
    }                                                                                                   \
    CW_Exception H##_reserve(V* self, size_t new_cap) {                                                 \
        CW_DEBUG(self != NULL);                                                                         \
        void* tmp = self->data;                                                                         \
        CW_Exception e = cw_vector_raw_reserve(&tmp, &self->capacity, new_cap, sizeof(T));              \
        if (e != CW_OK) return e;                                                                       \
        self->data = (T*)tmp;                                                                           \
        return CW_OK;                                                                                   \
    }                                                                                                   \
    T* H##_get(V* self, size_t pos) {                                                                   \
        CW_DEBUG(self != NULL);                                                                         \
        CW_DEBUG(pos < self->size);                                                                     \
        return self->data + pos;                                                                        \
    }                                                                                                   \
    const T* H##_get_const(const V* self, size_t pos) {                                                 \
        CW_DEBUG(self != NULL);                                                                         \
        CW_DEBUG(pos < self->size);                                                                     \
        return self->data + pos;                                                                        \
    }                                                                                                   \
    CW_Exception H##_at(V* self, size_t pos, T** out) {                                                 \
        CW_DEBUG(self != NULL && out != NULL);                                                          \
        if (pos >= self->size) {                                                                        \
            return CW_OUT_OF_RANGE;                                                                     \
        }                                                                                               \
        *out = self->data + pos;                                                                        \
        return CW_OK;                                                                                   \
    }                                                                                                   \
    CW_Exception H##_at_const(const V* self, size_t pos, const T** out) {                               \
        CW_DEBUG(self != NULL && out != NULL);                                                          \
        if (pos >= self->size) {                                                                        \
            return CW_OUT_OF_RANGE;                                                                     \
        }                                                                                               \
        *out = self->data + pos;                                                                        \
        return CW_OK;                                                                                   \
    }                                                                                                   \
    CW_Exception H##_push_back(V* self, const T* value) {                                               \
        CW_DEBUG(self != NULL && value != NULL);                                                        \
        void* tmp = self->data;                                                                         \
        CW_Exception e = cw_vector_raw_push_back(&tmp, &self->size, &self->capacity, sizeof(T), value); \
        if (e != CW_OK) return e;                                                                       \
        self->data = (T*)tmp;                                                                           \
        return CW_OK;                                                                                   \
    }                                                                                                   \
    void H##_pop_back(V* self) {                                                                        \
        CW_DEBUG(self != NULL);                                                                         \
        CW_DEBUG(self->size > 0);                                                                       \
        self->size--;                                                                                   \
    }                                                                                                   \
    bool H##_empty(const V* self) {                                                                     \
        CW_DEBUG(self != NULL);                                                                         \
        return self->size == 0;                                                                         \
    }                                                                                                   \
    void H##_clear(V* self) {                                                                           \
        CW_DEBUG(self != NULL);                                                                         \
        self->size = 0;                                                                                 \
    }