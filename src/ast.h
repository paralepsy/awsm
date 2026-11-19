#ifndef AWSM_AST_H
#define AWSM_AST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "insn.h"
#include "tok.h"
#include "util.h"

#define AWSM_AST_INSN_ANY                                                      \
  (AWSM_AST_INSN_IMM | AWSM_AST_INSN_REG | AWSM_AST_INSN_LAB)

typedef union awsm_ast_data_info {
  uint16_t num;
  chars str;
} awsm_ast_data_info;

typedef struct awsm_ast_data {
  chars name;
  uint64_t hash;
  bool number;
  awsm_ast_data_info info;
} awsm_ast_data;

typedef enum awsm_ast_insn_type {
  AWSM_AST_INSN_IMM = 1 << 0,
  AWSM_AST_INSN_REG = 1 << 1,
  AWSM_AST_INSN_LAB = 1 << 2,
} awsm_ast_insn_type;

typedef struct awsm_ast_insn_info {
  awsm_ast_insn_type type;
  union {
    uint16_t imm;
    awsm_insn_reg reg;
    struct {
      chars buf;
      bool code;
      uint64_t hash;
    } lab;
  } i;
} awsm_ast_insn_info;

ARENA_STUB(awsm_ast_insn_info)

typedef struct awsm_ast_insn {
  awsm_insn_type insn;
  awsm_tok_location loc;
  awsm_ast_insn_infos info;
} awsm_ast_insn;

ARENA_STUB(awsm_ast_insn)

typedef struct awsm_ast_code {
  chars name;
  uint64_t hash;
  awsm_ast_insns insn;
  awsm_tok_location loc;
} awsm_ast_code;

ARENA_STUB(awsm_ast_code)
ARENA_STUB(awsm_ast_data)

typedef struct awsm_ast {
  awsm_ast_datas data;
  awsm_ast_codes code;
} awsm_ast;

awsm_ast awsm_ast_ify(awsm_toks toks, Arena * arena);

#endif
