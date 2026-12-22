#pragma once
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
typedef unsigned char sa_family_t;
#ifndef AF_INET6
#define AF_INET6 AF_INET6
#endif
#ifndef INADDR_NONE
#define INADDR_NONE 0xffffffff
#endif
