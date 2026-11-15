#ifndef AWSM_UTIL_H
#define AWSM_UTIL_H

#include "arena.h" // IWYU pragma: export
#include "clog.h"  // IWYU pragma: export

#define ARENA_STUB(S, T)                                                       \
  typedef struct S {                                                           \
    T * items;                                                                 \
    size_t count, capacity;                                                    \
  } S;

ARENA_STUB(chars, char)

#define awsm_fatal(format)                                                     \
  do {                                                                         \
    clog(clog_error, format);                                                  \
    exit(EXIT_FAILURE);                                                        \
  } while (0)

#define awsm_fatalf(format, ...)                                               \
  do {                                                                         \
    clog(clog_error, format, __VA_ARGS__);                                     \
    exit(EXIT_FAILURE);                                                        \
  } while (0)

#endif
