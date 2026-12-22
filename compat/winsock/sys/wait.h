#pragma once
#include <windows.h>
#include <sys/types.h>
#ifndef WNOHANG
#define WNOHANG 1
#define WUNTRACED 2
#endif
int waitpid(pid_t,int*,int);
