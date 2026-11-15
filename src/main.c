#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>

#include "args.h"
#include "ast.h"
#include "tok.h"
#include "util.h"

int main(int argc, char ** argv) {
  (void)argc;
  Arena tmp = {0}, tok = {0}, str = {0}, arg = {0};

  awsm_args args = awsm_args_parse(argv, &arg);

  puts("awsm_args {");
  printf("  debug  = %s,\n", args.debug ? "true" : "false");
  printf("  inputs = %s,\n", args.inputs.items ? "[...]" : "[]");
  printf("  files  = %s,\n", args.files.items ? "[...]" : "[]");
  puts("}");

  arena_free(&tmp);

  if (!args.inputs.items)
    return 0;

  putchar('\n');
  awsm_toks toks = {0};
  for (size_t i = 0; i < args.inputs.count; i++)
    awsm_tok_ify(args, i, &toks, &tok, &str, &tmp);

  awsm_ast ast = awsm_ast_ify(toks, &tmp);
  arena_free(&tok);

  for (size_t i = 0; i < ast.data.count; i++) {
    if (ast.data.items[i].number)
      printf("data.%s = %" PRIu16 "\n", ast.data.items[i].name,
             ast.data.items[i].info.num);
    else
      printf("data.%s = \"%s\"\n", ast.data.items[i].name,
             ast.data.items[i].info.str);
  }

  for (size_t i = 0; i < ast.code.count; i++) {
    printf("code.%s {\n", ast.code.items[i].name);
    for (size_t j = 0; j < ast.code.items[i].insn.count; j++) {
      printf("  [%d] ", ast.code.items[i].insn.items[j].insn);
      for (size_t k = 0; k < ast.code.items[i].insn.items[j].info.count; k++) {
        if (k > 0)
          printf(", ");
        if (ast.code.items[i].insn.items[j].info.items[k].type ==
            AWSM_AST_INSN_IMM)
          printf("0x%04" PRIX16,
                 ast.code.items[i].insn.items[j].info.items[k].i.imm);
        else if (ast.code.items[i].insn.items[j].info.items[k].type ==
                 AWSM_AST_INSN_REG)
          printf("r%d", ast.code.items[i].insn.items[j].info.items[k].i.reg);
        else
          printf("%s%s",
                 ast.code.items[i].insn.items[j].info.items[k].i.lab.code
                     ? "code."
                     : "data.",
                 ast.code.items[i].insn.items[j].info.items[k].i.lab.buf);
      }
      printf(";\n");
    }
    printf("}\n");
  }

#ifdef AWSM_DEBUG
  arena_free(&tmp);
  arena_free(&str);
  arena_free(&arg);
#endif

  return 0;
}
