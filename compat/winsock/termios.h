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
#define VMIN 1
#define VTIME 0
struct termios { unsigned int c_iflag,c_oflag,c_cflag,c_lflag; unsigned char c_line; unsigned char c_cc[32]; };
typedef unsigned int tcflag_t;
int ioctl(int, unsigned long, ...);
