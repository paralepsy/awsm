#ifndef AWSM_AST_H
#define AWSM_AST_H

#include <stddef.h>
#include <stdint.h>

#include "insn.h"
#include "tok.h"
#include "util.h"

typedef struct awsm_ast_data_info {
  uint16_t num;
  char * str;
} awsm_ast_data_info;

typedef struct awsm_ast_data {
  char * name;
  uint64_t hash;
  bool number;
  awsm_ast_data_info info;
} awsm_ast_data;

typedef enum awsm_ast_insn_type {
  AWSM_AST_INSN_IMM,
  AWSM_AST_INSN_REG,
  AWSM_AST_INSN_LAB,
} awsm_ast_insn_type;

typedef struct awsm_ast_insn_info {
  awsm_ast_insn_type type;
  bool codordat;
  union {
    uint16_t imm;
    awsm_insn_reg reg;
    struct {
      char * buf;
      bool code;
    } lab;
  } i;
} awsm_ast_insn_info;

ARENA_STUB(awsm_ast_insn_infos, awsm_ast_insn_info)

typedef struct awsm_ast_insn {
  awsm_insn_type insn;
  awsm_ast_insn_infos info;
} awsm_ast_insn;

ARENA_STUB(awsm_ast_insns, awsm_ast_insn)

typedef struct awsm_ast_code {
  char * name;
  uint64_t hash;
  awsm_ast_insns insn;
} awsm_ast_code;

ARENA_STUB(awsm_ast_codes, awsm_ast_code)
ARENA_STUB(awsm_ast_datas, awsm_ast_data)

typedef struct awsm_ast {
  awsm_ast_datas data;
  awsm_ast_codes code;
} awsm_ast;

awsm_ast awsm_ast_ify(awsm_toks toks, Arena * arena);

#endif
