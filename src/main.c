#include <stddef.h>
#include <stdio.h>
#include <unistd.h>

#include "args.h"
#include "stb_ds.h"
#include "tok.h"

int main(int _, char ** argv) {
  awsm_args args = awsm_args_parse(argv);

  puts("awsm_args {");
  printf("  debug  = %s,\n", args.debug ? "true" : "false");
  printf("  inputs = %s,\n", args.inputs ? "[...]" : "[]");
  printf("  files  = %s,\n", args.files ? "[...]" : "[]");
  printf("  entry  = %u,\n", args.entry);
  printf("  sram   = %u,\n", args.sram);
  printf("  vram   = %u,\n", args.vram);
  puts("}\n");

  if (!args.inputs)
    return 0;

  for (ptrdiff_t i = 0; i < arrlen(args.inputs); i++) {
    awsm_tok * toks = awsm_tok_ify(args.inputs[i]);
    for (ptrdiff_t j = 0; j < arrlen(toks); j++) {
      awsm_tok tok = toks[j];
      printf("[%zu:%zu] ", tok.loc.line, tok.loc.col);

      switch (tok.type) {
      case AWSM_TOK_DATA:
        puts("DATA");
        break;
      case AWSM_TOK_CODE:
        puts("CODE");
        break;
      case AWSM_TOK_INSN:
        switch (tok.data.insn) {
        case AWSM_INSN_MOV:
          puts("INSN(MOV)");
          break;
        case AWSM_INSN_INT:
          puts("INSN(INT)");
          break;
        case AWSM_INSN_CLL:
          puts("INSN(CLL)");
          break;
        case AWSM_INSN_RET:
          puts("INSN(RET)");
          break;
        default:
          puts("INSN(UNKNOWN)");
          break;
        }
        break;
      case AWSM_TOK_REG:
        printf("REG(r%d)\n", tok.data.reg);
        break;
      case AWSM_TOK_IDENT:
        printf("IDENT(%s)\n", tok.data.str);
        break;
      case AWSM_TOK_STRING:
        printf("STRING(\"%s\")\n", tok.data.str);
        break;
      case AWSM_TOK_NUMBER:
        printf("NUMBER(%u)\n", tok.data.num);
        break;
      case AWSM_TOK_RBRACE:
        puts("RBRACE('}')");
        break;
      case AWSM_TOK_LBRACE:
        puts("LBRACE('{')");
        break;
      case AWSM_TOK_COMMA:
        puts("COMMA(',')");
        break;
      case AWSM_TOK_DOT:
        puts("DOT('.')");
        break;
      case AWSM_TOK_SEMI:
        puts("SEMI(';')");
        break;
      case AWSM_TOK_EQ:
        puts("EQ('=')");
        break;
      default:
        puts("UNKNOWN");
        break;
      }
    }
  }

  return 0;
}
