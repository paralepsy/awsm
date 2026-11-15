#ifndef AWSM_TOK_H
#define AWSM_TOK_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "args.h"
#include "insn.h"
#include "util.h"

typedef enum awsm_tok_type {
  AWSM_TOK_EOF,
  AWSM_TOK_DATA,
  AWSM_TOK_CODE,
  AWSM_TOK_INSN,
  AWSM_TOK_REG,
  AWSM_TOK_IDENT,
  AWSM_TOK_STRING,
  AWSM_TOK_NUMBER,
  AWSM_TOK_RBRACE,
  AWSM_TOK_LBRACE,
  AWSM_TOK_COMMA,
  AWSM_TOK_DOT,
  AWSM_TOK_SEMI,
  AWSM_TOK_EQ
} awsm_tok_type;

typedef struct awsm_tok_location {
  char * file;
  size_t line, col;
} awsm_tok_location;

typedef union awsm_tok_data {
  awsm_insn_type insn;
  awsm_insn_reg reg;
  uint16_t num;
  char * str;
} awsm_tok_data;

typedef struct awsm_tok {
  char * capt;
  awsm_tok_type type;
  awsm_tok_data data;
  awsm_tok_location loc;
} awsm_tok;

ARENA_STUB(awsm_toks, awsm_tok)

void awsm_tok_ify(awsm_args args, size_t idx, awsm_toks * toks,
                  Arena * tok_arena, Arena * str_arena, Arena * tmp_arena);

#endif
