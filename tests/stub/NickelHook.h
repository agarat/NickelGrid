#pragma once
#include <cstdio>
#define nh_log(...) (fprintf(stderr, __VA_ARGS__), fputc('\n', stderr))
