#ifndef AWSM_ARGS_H
#define AWSM_ARGS_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include "util.h"

#ifndef AWSM_VERSION
  #error "AWSM_VERSION is undefined"
#endif

typedef struct awsm_file {
  char * id;
  FILE * fp;
} awsm_file;

ARENA_STUB(awsm_files, awsm_file)

typedef struct awsm_args {
  awsm_files inputs;
  awsm_files files;
  bool debug;
} awsm_args;

awsm_args awsm_args_parse(char ** argv, Arena * arena);

#endif
