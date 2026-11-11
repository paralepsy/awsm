#ifndef AWSM_ARGS_H
#define AWSM_ARGS_H

#include <stdbool.h>
#include <stdint.h>

#ifndef AWSM_VERSION
  #error "AWSM_VERSION is undefined"
#endif

typedef struct awsm_stream {
  uint16_t id;
  int fd;
} awsm_stream;

typedef struct awsm_args {
  int * inputs;
  awsm_stream * streams;

  uint16_t entry;
  bool debug;
} awsm_args;

awsm_args awsm_args_parse(char ** argv);

#endif
