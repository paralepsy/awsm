#ifndef AWSM_UTIL_H
#define AWSM_UTIL_H

#include <stdint.h>

#include "arena.h" // IWYU pragma: export
#include "clog.h"  // IWYU pragma: export

extern uint8_t priority;

#define ARENA_STUB(T)                                                          \
  typedef struct T##s {                                                        \
    T * items;                                                                 \
    size_t count, capacity;                                                    \
  } T##s;

ARENA_STUB(char)

#define awsm_debug(format) clogp(clog_debug, priority, format)
#define awsm_debugf(format, ...)                                               \
  clogp(clog_debug, priority, format, __VA_ARGS__)

#define awsm_info(format) clogp(clog_info, priority, format)
#define awsm_infof(format, ...) clogp(clog_info, priority, format, __VA_ARGS__)

#define awsm_fatal(format)                                                     \
  (clogp(clog_error, priority, format), exit(EXIT_FAILURE))

#define awsm_fatalf(format, ...)                                               \
  (clogp(clog_error, priority, format, __VA_ARGS__), exit(EXIT_FAILURE))

static inline uint64_t awsm_fnv1a64(chars s) {
  uint64_t h = 0xcbf29ce484222325ULL;
  for (size_t i = 0; i < s.count; ++i)
    h = (h ^ (uint8_t)s.items[i]) * 0x100000001b3ULL;
  return h;
}

#endif
