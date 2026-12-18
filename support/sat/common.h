#pragma once

#include <stdbool.h>
#include <windef.h>

void change_to_self_dir();
void clean_shared_libs();
bool dlopen_tls_ok();
void error_exit(const char *msg);
void flush_console_and_get_char();
void install_shared_libs();
bool is_nt();
bool is_utf8_acp();
bool lt_vista();
bool lt_win98();
bool lto_bigobj_ok();
void mkdir_p(const wchar_t *dir);
bool path_utf8_ok();
void prepend_to_env_path(const wchar_t *path);
int resolve_mingw_bin_dir(wchar_t dir[MAX_PATH]);
int resolve_mingw_lib_shared_dir(wchar_t dir[MAX_PATH]);
int resolve_mingw_root_dir(wchar_t dir[MAX_PATH]);
int resolve_self_dir(wchar_t dir[MAX_PATH]);
int resolve_ucrt_dir(wchar_t dir[MAX_PATH]);
void set_path();
HANDLE spawn(const wchar_t *argv[]);
int wait(HANDLE process);
