#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include "app.h"
#include "instance.h"

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show_command) {
    (void)previous;
    (void)command_line;

    CW_Instance single_instance = {0};
    const CW_InstanceResult instance_result = cw_instance_acquire(
        &single_instance, CW_APP_SINGLE_INSTANCE_MUTEX, CW_APP_MAIN_WINDOW_CLASS, CW_APP_ACTIVATE_MESSAGE);
    if (instance_result == CW_INSTANCE_ERROR) return 1;
    if (instance_result == CW_INSTANCE_SECONDARY) return 0;

    int exit_code = 1;
    CW_App app = {0};
    if (cw_app_init(&app, instance)) {
        exit_code = cw_app_run(&app, show_command);
        cw_app_dtor(&app);
    }
    cw_instance_dtor(&single_instance);
    return exit_code;
}
