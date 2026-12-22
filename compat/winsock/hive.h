#pragma once
#include <windows.h>
typedef void *hive_t;
typedef void *hive_iter_t;
hive_t hive_new(int size);
int hive_open(const char*, hive_t*);
int hive_insert(hive_t hive, const char *key, const void *val, int len);
int hive_iter_begin(hive_t, hive_iter_t*);
int hive_iter_next(hive_t hive, hive_iter_t it, void *ctx, void **out);
int hive_next(hive_iter_t*);
