#pragma once
#include <winsock2.h>
#include <windows.h>
#define FNM_NOSYM 0
#define FNM_PERIOD 4
#define FNM_NOESC 2
int fnmatch(const char*,const char*,int);
