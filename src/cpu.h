#ifndef AWSM_CPU_H
#define AWSM_CPU_H

#include <stdbool.h>

#include "args.h"
#include "ast.h"
#include "util.h"

typedef struct awsm_cpu_sym {
  chars name;
  uint64_t hash;
  uint16_t addr;
  bool code;
} awsm_cpu_sym;

ARENA_STUB(awsm_cpu_sym)

typedef struct awsm_cpu {
  awsm_cpu_syms syms;
  awsm_args args;
  awsm_ast ast;

  uint8_t ram[32768 + 256 * 128];
  uint16_t reg[16];

  Arena * arena;
  int status;
} awsm_cpu;

void awsm_cpu_lnk(awsm_cpu * cpu);

void awsm_cpu_run(awsm_cpu * cpu);

#endif
