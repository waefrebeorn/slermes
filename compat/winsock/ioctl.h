#pragma once
#include <winsock2.h>
#include <windows.h>
#define ECHO 8
#define ICANON 2
#define ISIG 1
#define IEXTEN 0x800
#define IXON 0x400
#define ICRNL 0x100
#define OPOST 0x1
int ioctl(int, unsigned long, ...);
