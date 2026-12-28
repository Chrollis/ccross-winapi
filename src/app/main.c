#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include "app.h"

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command_line, int show_command) {
    (void)previous;
    (void)command_line;

    CW_App app = {0};
    if (!cw_app_init(&app, instance)) return 1;

    const int exit_code = cw_app_run(&app, show_command);
    cw_app_dtor(&app);
    return exit_code;
}
