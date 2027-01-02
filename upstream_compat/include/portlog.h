#ifndef PORTLOG_H
#define PORTLOG_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { PL_DEBUG, PL_INFO, PL_WARN, PL_ERROR } pl_level;
/* Single logger instance, initialized before worker threads. */
int pl_open(const char *directory, const char *build_id);
void pl_close(void);
void pl_event(pl_level level, const char *category, const char *fmt, ...);
void pl_record(unsigned kind,unsigned caller,unsigned detail,unsigned value);
void pl_stage(const char *stage);
void pl_trace(uint32_t guest_address, const char *name);
void pl_api(const char *name, uint32_t caller, uint32_t result);
void pl_missing(const char *name, uint32_t caller);
void pl_file(const char *path, const char *action, int result, uint64_t bytes);
void pl_heartbeat(void);
int pl_watchdog_start(unsigned timeout_ms);
/* On ordinary error (not in asynchronous signal context), persist recent trace. */
void pl_flush(void);
/* Host POSIX signal markers; disabled on PPU pending validation. */
int pl_install_crash_markers(void);
#ifdef __cplusplus
}
#endif
#endif
