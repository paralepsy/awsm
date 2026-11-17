#include "ast.h"

#include <string.h>

#include "tok.h"
#include "util.h"

static inline uint64_t awsm_ast_fnv1a64(chars s) {
  uint64_t h = 0xcbf29ce484222325ULL;
  for (size_t i = 0; i < s.count; ++i) {
    h = (h ^ (uint8_t)s.items[i]) * 0x100000001b3ULL;
  }
  return h;
}

static inline bool awsm_ast_at_eof(awsm_tok * toks, size_t i) {
  return toks[i].type == AWSM_TOK_EOF;
}

static inline awsm_tok awsm_ast_peek(awsm_tok * toks, size_t i) {
  return toks[i];
}

static inline awsm_tok awsm_ast_advance(awsm_tok * toks, size_t * i) {
  return awsm_ast_at_eof(toks, *i) ? toks[*i] : toks[(*i)++];
}

static inline awsm_tok awsm_ast_expect(awsm_tok * toks, size_t * i,
                                       awsm_tok expect) {
  awsm_tok tok = awsm_ast_peek(toks, *i);

  if (tok.type != expect.type)
    awsm_fatalf("ast[%s:%zu:%zu]: expected token like:\n\t%s\n\tgot:\n\t%s",
                tok.loc.file, tok.loc.line, tok.loc.col, expect.capt, tok.capt);

  return awsm_ast_advance(toks, i);
}

awsm_ast awsm_ast_ify(awsm_toks toks, Arena * arena) {
  arena_da_append(arena, &toks,
                  ((awsm_tok){.type = AWSM_TOK_EOF, .capt = "EOF"}));
  awsm_ast ast = {0};
  awsm_tok tok = {0};
  size_t i = 0;

  while (!awsm_ast_at_eof(toks.items, i)) {
    tok = awsm_ast_advance(toks.items, &i);
    switch (tok.type) {
    case AWSM_TOK_DATA:
      awsm_ast_expect(toks.items, &i,
                      (awsm_tok){.type = AWSM_TOK_DOT, .capt = "."});

      tok = awsm_ast_expect(
          toks.items, &i,
          (awsm_tok){.type = AWSM_TOK_IDENT, .capt = "identifier"});

      awsm_ast_data data = {.name = tok.data.str,
                            .hash = awsm_ast_fnv1a64(tok.data.str)};

      for (size_t j = 0; j < ast.data.count; j++) {
        awsm_ast_data other = ast.data.items[j];
        if (other.hash == data.hash &&
            !strncmp(other.name.items, data.name.items,
                     other.name.count > data.name.count ? other.name.count
                                                        : data.name.count))
          awsm_fatalf("ast[%s:%zu:%zu]: data item already exists:\n\t%s",
                      tok.loc.file, tok.loc.line, tok.loc.col, data.name);
      }

      awsm_ast_expect(toks.items, &i,
                      (awsm_tok){.type = AWSM_TOK_EQ, .capt = "="});

      tok = awsm_ast_peek(toks.items, i);
      if (tok.type == AWSM_TOK_STRING)
        data.info.str = tok.data.str;
      else if (tok.type == AWSM_TOK_NUMBER)
        (data.info.num = tok.data.num, data.number = true);
      else
        awsm_fatalf("ast[%s:%zu:%zu]: expected token like:\n\tstring || "
                    "number\n\tgot:\n\t%s",
                    tok.loc.file, tok.loc.line, tok.loc.col, tok.capt);

      awsm_ast_advance(toks.items, &i);
      awsm_ast_expect(toks.items, &i,
                      (awsm_tok){.type = AWSM_TOK_SEMI, .capt = ";"});
      arena_da_append(arena, &ast.data, data);
      break;
    case AWSM_TOK_CODE:
      awsm_ast_expect(toks.items, &i,
                      (awsm_tok){.type = AWSM_TOK_DOT, .capt = "."});

      tok = awsm_ast_expect(
          toks.items, &i,
          (awsm_tok){.type = AWSM_TOK_IDENT, .capt = "identifier"});

      awsm_ast_code code = {.name = tok.data.str,
                            .hash = awsm_ast_fnv1a64(tok.data.str)};

      for (size_t j = 0; j < ast.code.count; j++) {
        awsm_ast_code other = ast.code.items[j];
        if (other.hash == code.hash &&
            !strncmp(other.name.items, code.name.items,
                     other.name.count > code.name.count ? other.name.count
                                                        : code.name.count))
          awsm_fatalf("ast[%s:%zu:%zu]: code item already exists:\n\t%s",
                      tok.loc.file, tok.loc.line, tok.loc.col, code.name);
      }

      awsm_ast_expect(toks.items, &i,
                      (awsm_tok){.type = AWSM_TOK_LBRACE, .capt = "{"});

      bool in_insn = false;
      awsm_ast_insn insn = {0};

      while (!awsm_ast_at_eof(toks.items, i) &&
             awsm_ast_peek(toks.items, i).type != AWSM_TOK_RBRACE) {
        tok = awsm_ast_advance(toks.items, &i);

        if (in_insn) {
          if (tok.type == AWSM_TOK_SEMI && insn.info.count == 0) {
            arena_da_append(arena, &code.insn, insn);
            insn = (awsm_ast_insn){0};
            in_insn = false;
            continue;
          }

          if (tok.type == AWSM_TOK_NUMBER) {
            arena_da_append(arena, &insn.info,
                            ((awsm_ast_insn_info){.type = AWSM_AST_INSN_IMM,
                                                  .i.imm = tok.data.num}));
          } else if (tok.type == AWSM_TOK_REG) {
            arena_da_append(arena, &insn.info,
                            ((awsm_ast_insn_info){.type = AWSM_AST_INSN_REG,
                                                  .i.reg = tok.data.reg}));
          } else if (tok.type == AWSM_TOK_CODE || tok.type == AWSM_TOK_DATA) {
            bool is_code = (tok.type == AWSM_TOK_CODE);
            awsm_ast_expect(toks.items, &i,
                            (awsm_tok){.type = AWSM_TOK_DOT, .capt = "."});
            awsm_tok ident = awsm_ast_expect(
                toks.items, &i,
                (awsm_tok){.type = AWSM_TOK_IDENT, .capt = "identifier"});

            arena_da_append(
                arena, &insn.info,

                ((awsm_ast_insn_info){
                    .type = AWSM_AST_INSN_LAB,
                    .i.lab = {.buf = ident.data.str, .code = is_code}}));
          } else {
            awsm_fatalf("ast[%s:%zu:%zu]: expected token like:\n\tnumber || "
                        "register || label\n\tgot:\n\t%s",
                        tok.loc.file, tok.loc.line, tok.loc.col, tok.capt);
          }

          tok = awsm_ast_peek(toks.items, i);

          if (tok.type == AWSM_TOK_COMMA) {
            awsm_ast_advance(toks.items, &i);
          } else if (tok.type == AWSM_TOK_SEMI) {
            awsm_ast_advance(toks.items, &i);
            arena_da_append(arena, &code.insn, insn);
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
        tok = awsm_ast_peek(toks.items, i);
        awsm_fatalf("ast[%s:%zu:%zu]: expected token like:\n\tnumber || "
                    "register || , || ;\n\tgot:\n\t%s",
                    tok.loc.file, tok.loc.line, tok.loc.col, tok.capt);
      }

      awsm_ast_expect(toks.items, &i,
                      (awsm_tok){.type = AWSM_TOK_RBRACE, .capt = "}"});

      arena_da_append(arena, &ast.code, code);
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
