#ifndef AWSM_ARGS_H
#define AWSM_ARGS_H

#include <stdbool.h>
#include <stdint.h>

#ifndef AWSM_VERSION
  #error "AWSM_VERSION is undefined"
#endif

typedef struct awsm_file {
  uint16_t id;
  int fd;
} awsm_file;

typedef struct awsm_args {
  int * inputs;
  awsm_file * files;

  uint16_t entry, sram, vram;

  bool debug;
} awsm_args;

awsm_args awsm_args_parse(char ** argv);

#endif
