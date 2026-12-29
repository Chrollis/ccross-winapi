#pragma once
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

typedef enum CW_InstanceResult {
    CW_INSTANCE_PRIMARY,
    CW_INSTANCE_SECONDARY,
    CW_INSTANCE_ERROR,
} CW_InstanceResult;

/*
 * CW_Instance owns a named mutex handle for the lifetime of the primary process.
 * A secondary instance holds no handle after acquisition.
 */
typedef struct CW_Instance {
    HANDLE mutex;
} CW_Instance;

CW_InstanceResult cw_instance_acquire(
    CW_Instance* instance, const wchar_t* mutex_name, const wchar_t* window_class, UINT activate_message);
void cw_instance_dtor(CW_Instance* instance);
