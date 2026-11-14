#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>

#include "args.h"
#include "ast.h"
#include "stb_ds.h"
#include "tok.h"

int main(int argc, char ** argv) {
  (void)argc;
  awsm_args args = awsm_args_parse(argv);

  puts("awsm_args {");
  printf("  debug  = %s,\n", args.debug ? "true" : "false");
  printf("  inputs = %s,\n", args.inputs ? "[...]" : "[]");
  printf("  files  = %s,\n", args.files ? "[...]" : "[]");
  printf("  entry  = %s,\n", args.entry);
  printf("  sram   = %u,\n", args.sram);
  printf("  width  = %u,\n", args.width);
  printf("  height = %u,\n", args.height);
  puts("}");

  if (!args.inputs)
    return 0;

  putchar('\n');
  awsm_tok * toks = NULL;
  for (ptrdiff_t i = 0; i < arrlen(args.inputs); i++)
    awsm_tok_ify(args, i, &toks);

  arrput(toks, ((awsm_tok){.type = AWSM_TOK_EOF, .capt = "EOF"}));

  awsm_ast ast = awsm_ast_ify(toks);

  for (ptrdiff_t i = 0; i < arrlen(ast.data); i++) {
    if (ast.data[i].type == AWSM_AST_DATA_STRING)
      printf("data.%s = \"%s\"\n", ast.data[i].name, ast.data[i].info.str);
    else
      printf("data.%s = %" PRIu16 "\n", ast.data[i].name, ast.data[i].info.num);
  }

  for (ptrdiff_t i = 0; i < arrlen(ast.code); i++) {
    printf("code.%s {\n", ast.code[i].name);
    for (ptrdiff_t j = 0; j < arrlen(ast.code[i].insn); j++) {
      printf("  [%d] ", ast.code[i].insn[j].insn);
      for (ptrdiff_t k = 0; k < arrlen(ast.code[i].insn[j].info); k++) {
        if (k > 0)
          printf(", ");
        if (ast.code[i].insn[j].info[k].type == AWSM_AST_INSN_IMM)
          printf("0x%04" PRIX16, ast.code[i].insn[j].info[k].i.imm);
        else if (ast.code[i].insn[j].info[k].type == AWSM_AST_INSN_REG)
          printf("r%d", ast.code[i].insn[j].info[k].i.reg);
        else
          printf("%s", ast.code[i].insn[j].info[k].i.lab);
      }
      printf(";\n");
    }
    printf("}\n");
  }
  return 0;
}
