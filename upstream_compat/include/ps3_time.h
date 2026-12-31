#pragma once
#ifdef PROBE_PS3
#include <time.h>
#include <unistd.h>
#include <lv2/systime.h>
#ifndef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC 1
static inline int probe_clock_gettime(int clk, struct timespec *ts) {
    (void)clk; unsigned long long us=sysGetSystemTime();
    ts->tv_sec=us/1000000ull; ts->tv_nsec=(us%1000000ull)*1000ull; return 0;
}
#define clock_gettime probe_clock_gettime
#endif
static inline int probe_nanosleep(const struct timespec *t, struct timespec *rem) {
    (void)rem; return usleep((unsigned long)(t->tv_sec*1000000ull + t->tv_nsec/1000));
}
#define nanosleep probe_nanosleep
#endif
