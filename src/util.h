#ifndef AWSM_UTIL_H
#define AWSM_UTIL_H

#include "clog.h" // IWYU pragma: export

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

static inline uint16_t awsm_hash(char * s) {
  uint32_t h = 2166136261U;
  while (*s)
    h = (h ^ (unsigned char)*s++) * 16777619U;
  return (h >> 16) ^ h;
}

#endif
