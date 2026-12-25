#pragma once

typedef enum CW_Exception {
    CW_OK = 0,
    CW_BAD_ALLOC,
    CW_OUT_OF_RANGE,
    CW_LENGTH_ERROR,
    CW_INVALID_ARGUMENT,
} CW_Exception;

[[noreturn]] void cw_assertion_failed(const char* expression, const char* file, int line, const char* function);

#define CW_ASSERT(condition) ((condition) ? (void)0 : cw_assertion_failed(#condition, __FILE__, __LINE__, __func__))

#if defined(CW_NDEBUG)
#define CW_DEBUG(condition) ((void)0)
#else
#define CW_DEBUG(condition) CW_ASSERT(condition)
#endif