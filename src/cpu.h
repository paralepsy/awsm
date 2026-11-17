#ifndef AWSM_CPU_H
#define AWSM_CPU_H

#include <stdint.h>

#include "ast.h"

typedef struct awsm_cpu_symtab {
  char * name;
  uint64_t hash;
  uint16_t addr;
  bool code;
} awsm_cpu_symtab;

typedef struct awsm_cpu {
  uint8_t ram[32768 + 256 * 128];
  uint16_t reg[AWSM_INSN_RF];

  size_t code;
  size_t ip;
} awsm_cpu;

awsm_cpu_symtab awsm_cpu_lnk(awsm_cpu cpu, awsm_ast ast);

void awsm_cpu_run(awsm_cpu cpu, awsm_ast ast, awsm_cpu_symtab stab);

#endif
