#pragma once
#include <winsock2.h>
#include <windows.h>
#include "poll.h"
typedef unsigned long async_poll_t;
typedef int (*async_poll_read_cb_t)(void *arg, int events, int res);
typedef int (*async_poll_write_cb_t)(void *arg, int events, int res);
int async_poll(struct pollfd *, async_poll_t, int);
int async_poll_add_reader(void *loop, int fd, async_poll_read_cb_t cb, void *arg);
int async_poll_add_writer(void *loop, int fd, async_poll_write_cb_t cb, void *arg);
int async_poll_remove_fd(void *loop, int fd);
