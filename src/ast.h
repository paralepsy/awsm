#ifndef AWSM_AST_H
#define AWSM_AST_H

#include <stddef.h>
#include <stdint.h>

#include "insn.h"
#include "tok.h"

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

typedef struct awsm_ast_insn {
  awsm_insn_type insn;
  awsm_ast_insn_info * info;
} awsm_ast_insn;

typedef enum awsm_ast_data_type {
  AWSM_AST_DATA_STRING,
  AWSM_AST_DATA_NUMBER,
} awsm_ast_data_type;

typedef struct awsm_ast_data_info {
  uint16_t num;
  char * str;
} awsm_ast_data_info;

typedef struct awsm_ast_data {
  char * name;
  awsm_ast_data_type type;
  awsm_ast_data_info info;
} awsm_ast_data;

typedef struct awsm_ast_code {
  char * name;
  awsm_ast_insn * insn;
} awsm_ast_code;

typedef struct awsm_ast {
  awsm_ast_data * data;
  awsm_ast_code * code;
} awsm_ast;

awsm_ast awsm_ast_ify(awsm_tok * toks);

#endif
