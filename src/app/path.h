#pragma once
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

bool cw_path_executable_dir(wchar_t out[MAX_PATH]);
bool cw_path_join(const wchar_t* base, const wchar_t* path, wchar_t out[MAX_PATH]);
bool cw_path_parent(const wchar_t* path, wchar_t out[MAX_PATH]);
bool cw_path_config_file(wchar_t out[MAX_PATH]);
