#include "ast.h"

#include "tok.h"
#include "util.h"

static inline bool awsm_ast_at_eof(awsm_tok * toks, ptrdiff_t i) {
  return toks[i].type == AWSM_TOK_EOF;
}

static inline awsm_tok awsm_ast_peek(awsm_tok * toks, ptrdiff_t i) {
  return toks[i];
}

static inline awsm_tok awsm_ast_advance(awsm_tok * toks, ptrdiff_t * i) {
  return awsm_ast_at_eof(toks, *i) ? toks[*i] : toks[(*i)++];
}

static inline awsm_tok awsm_ast_expect(awsm_tok * toks, ptrdiff_t * i,
                                       awsm_tok expect) {
  awsm_tok tok = awsm_ast_peek(toks, *i);

  if (tok.type != expect.type)
    awsm_fatalf("ast[%s:%zu:%zu]: expected token like:\n\t%s\n\tgot:\n\t%s",
                tok.loc.file, tok.loc.line, tok.loc.col, expect.capt, tok.capt);

  return awsm_ast_advance(toks, i);
}

awsm_ast awsm_ast_ify(awsm_tok * toks) {
  awsm_ast ast = {0};
  awsm_tok tok = {0};
  ptrdiff_t i = 0;

  while (!awsm_ast_at_eof(toks, i)) {
    tok = awsm_ast_advance(toks, &i);
    switch (tok.type) {
    case AWSM_TOK_DATA:
      awsm_ast_expect(toks, &i, (awsm_tok){.type = AWSM_TOK_DOT, .capt = "."});
      awsm_ast_data data = {
          .name = awsm_ast_expect(
                      toks, &i,
                      (awsm_tok){.type = AWSM_TOK_IDENT, .capt = "identifier"})
                      .data.str,
      };
      awsm_ast_expect(toks, &i, (awsm_tok){.type = AWSM_TOK_EQ, .capt = "="});

      tok = awsm_ast_peek(toks, i);
      if (tok.type == AWSM_TOK_STRING)
        data.info.str = tok.data.str;
      else if (tok.type == AWSM_TOK_NUMBER)
        data.info.num = tok.data.num;
      else
        awsm_fatalf("ast[%s:%zu:%zu]: expected token like:\n\tstring || "
                    "number\n\tgot:\n\t%s",
                    tok.loc.file, tok.loc.line, tok.loc.col, tok.capt);

      awsm_ast_advance(toks, &i);
      awsm_ast_expect(toks, &i, (awsm_tok){.type = AWSM_TOK_SEMI, .capt = ";"});
      arrput(ast.data, data);
      break;
    case AWSM_TOK_CODE:
      awsm_ast_expect(toks, &i, (awsm_tok){.type = AWSM_TOK_DOT, .capt = "."});
      awsm_ast_code code = {
          .name = awsm_ast_expect(
                      toks, &i,
                      (awsm_tok){.type = AWSM_TOK_IDENT, .capt = "identifier"})
                      .data.str};
      awsm_ast_expect(toks, &i,
                      (awsm_tok){.type = AWSM_TOK_LBRACE, .capt = "{"});

      bool in_insn = false;
      awsm_ast_insn insn = {0};

      while (!awsm_ast_at_eof(toks, i) &&
             awsm_ast_peek(toks, i).type != AWSM_TOK_RBRACE) {
        tok = awsm_ast_advance(toks, &i);

        if (in_insn) {
          if (tok.type == AWSM_TOK_SEMI && arrlen(insn.info) == 0) {
            arrput(code.insn, insn);
            insn = (awsm_ast_insn){0};
            in_insn = false;
            continue;
          }

          if (tok.type == AWSM_TOK_NUMBER) {
            arrput(insn.info, ((awsm_ast_insn_info){.type = AWSM_AST_INSN_IMM,
                                                    .i.imm = tok.data.num}));
          } else if (tok.type == AWSM_TOK_REG) {
            arrput(insn.info, ((awsm_ast_insn_info){.type = AWSM_AST_INSN_REG,
                                                    .i.reg = tok.data.reg}));
          } else if (tok.type == AWSM_TOK_CODE || tok.type == AWSM_TOK_DATA) {
            bool is_code = (tok.type == AWSM_TOK_CODE);
            awsm_ast_expect(toks, &i,
                            (awsm_tok){.type = AWSM_TOK_DOT, .capt = "."});
            awsm_tok ident = awsm_ast_expect(
                toks, &i,
                (awsm_tok){.type = AWSM_TOK_IDENT, .capt = "identifier"});

            arrput(insn.info,
                   ((awsm_ast_insn_info){
                       .type = AWSM_AST_INSN_LAB,
                       .i.lab = {.buf = ident.data.str, .code = is_code}}));
          } else {
            awsm_fatalf("ast[%s:%zu:%zu]: expected token like:\n\tnumber || "
                        "register || label\n\tgot:\n\t%s",
                        tok.loc.file, tok.loc.line, tok.loc.col, tok.capt);
          }

          tok = awsm_ast_peek(toks, i);

          if (tok.type == AWSM_TOK_COMMA) {
            awsm_ast_advance(toks, &i);
          } else if (tok.type == AWSM_TOK_SEMI) {
            awsm_ast_advance(toks, &i);
            arrput(code.insn, insn);
            insn = (awsm_ast_insn){0};
            in_insn = false;
          } else {
            awsm_fatalf("ast[%s:%zu:%zu]: expected token like:\n\t, || "
                        ";\n\tgot:\n\t%s",
                        tok.loc.file, tok.loc.line, tok.loc.col, tok.capt);
          }

          continue;
        }

        if (tok.type == AWSM_TOK_INSN) {
          in_insn = true;
          insn.insn = tok.data.insn;
          continue;
        }

        awsm_fatalf("ast[%s:%zu:%zu]: expected token "
                    "like:\n\tinstruction || }\n\tgot:\n\t%s",
                    tok.loc.file, tok.loc.line, tok.loc.col, tok.capt);
      }

      if (in_insn) {
        tok = awsm_ast_peek(toks, i);
        awsm_fatalf("ast[%s:%zu:%zu]: expected token like:\n\tnumber || "
                    "register || , || ;\n\tgot:\n\t%s",
                    tok.loc.file, tok.loc.line, tok.loc.col, tok.capt);
      }

      awsm_ast_expect(toks, &i,
                      (awsm_tok){.type = AWSM_TOK_RBRACE, .capt = "}"});

      arrput(ast.code, code);
      break;
    default:
      awsm_fatalf(
          "ast[%s:%zu:%zu] encountered unrecognized top-level token:\n\t%s",
          tok.loc.file, tok.loc.line, tok.loc.col, tok.capt);
      break;
    }
  }

  return ast;
}
