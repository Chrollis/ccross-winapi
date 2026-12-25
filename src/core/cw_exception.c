#include "cw_exception.h"
#include <stdio.h>
#include <stdlib.h>

[[noreturn]] void cw_assertion_failed(const char* expression, const char* file, int line, const char* function) {
    fprintf(stderr, "PT_ASSERT failed: %s\n  at %s:%d (%s)\n", expression, file, line, function);
    fflush(stderr);
    exit(EXIT_FAILURE);
}