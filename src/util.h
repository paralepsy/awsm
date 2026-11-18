#ifndef AWSM_UTIL_H
#define AWSM_UTIL_H

#include "arena.h" // IWYU pragma: export
#include "clog.h"  // IWYU pragma: export

#define ARENA_STUB(T)                                                          \
  typedef struct T##s {                                                        \
    T * items;                                                                 \
    size_t count, capacity;                                                    \
  } T##s;

ARENA_STUB(char)

#define awsm_fatal(format) (clog(clog_error, format), exit(EXIT_FAILURE))

#define awsm_fatalf(format, ...)                                               \
  do {                                                                         \
    clog(clog_error, format, __VA_ARGS__);                                     \
    exit(EXIT_FAILURE);                                                        \
  } while (0)

static inline uint64_t awsm_fnv1a64(chars s) {
  uint64_t h = 0xcbf29ce484222325ULL;
  for (size_t i = 0; i < s.count; ++i)
    h = (h ^ (uint8_t)s.items[i]) * 0x100000001b3ULL;
  return h;
}

#endif
