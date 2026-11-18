#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>

#include "args.h"
#include "ast.h"
#include "cpu.h"
#include "tok.h"
#include "util.h"

int main(int argc, char ** argv) {
  (void)argc;
  Arena immortal = {0}, mortal = {0}, demortal = {0};

  awsm_args args = awsm_args_parse(argv, &mortal);

  puts("awsm_args {");
  printf("  debug  = %s,\n", args.debug ? "true" : "false");
  printf("  inputs = %s,\n", args.inputs.items ? "[...]" : "[]");
  printf("  files  = %s,\n", args.files.items ? "[...]" : "[]");
  puts("}");

  if (!args.inputs.items)
    return 0;

  putchar('\n');
  awsm_toks toks = {0};
  for (size_t i = 0; i < args.inputs.count; i++) {
    awsm_tok_ify(args, i, &toks, &mortal, &immortal, &demortal);
    arena_free(&demortal);
  }

  awsm_ast ast = awsm_ast_ify(toks, &immortal);
  arena_free(&mortal);

  static const char * const awsm_reg_names[] = {
      [AWSM_INSN_R0] = "r0", [AWSM_INSN_R1] = "r1", [AWSM_INSN_R2] = "r2",
      [AWSM_INSN_R3] = "r3", [AWSM_INSN_R4] = "r4", [AWSM_INSN_R5] = "r5",
      [AWSM_INSN_R6] = "r6", [AWSM_INSN_R7] = "r7", [AWSM_INSN_R8] = "r8",
      [AWSM_INSN_R9] = "r9", [AWSM_INSN_RA] = "ra", [AWSM_INSN_RB] = "rb",
      [AWSM_INSN_RC] = "rc", [AWSM_INSN_BP] = "bp", [AWSM_INSN_SP] = "sp",
      [AWSM_INSN_IP] = "ip",
  };

  static const char * const awsm_insn_names[] = {
      [AWSM_INSN_LOD] = "lod", [AWSM_INSN_STR] = "str", [AWSM_INSN_ADD] = "add",
      [AWSM_INSN_SUB] = "sub", [AWSM_INSN_MUL] = "mul", [AWSM_INSN_DIV] = "div",
      [AWSM_INSN_SHF] = "shf", [AWSM_INSN_AND] = "and", [AWSM_INSN_ORR] = "orr",
      [AWSM_INSN_XOR] = "xor", [AWSM_INSN_EQQ] = "eqq", [AWSM_INSN_LTU] = "ltu",
      [AWSM_INSN_LTS] = "lts", [AWSM_INSN_JIZ] = "jiz", [AWSM_INSN_JNZ] = "jnz",
      [AWSM_INSN_INT] = "int",
  };

  for (size_t i = 0; i < ast.data.count; ++i) {
    awsm_ast_data d = ast.data.items[i];
    printf("data.%.*s = ", (int)d.name.count, d.name.items);
    if (d.number) {
      printf("%u;\n", d.info.num);
    } else {
      printf("\"");
      for (size_t c = 0; c < d.info.str.count; ++c) {
        unsigned char ch = (unsigned char)d.info.str.items[c];
        switch (ch) {
        case '\n':
          printf("\\n");
          break;
        case '\r':
          printf("\\r");
          break;
        case '\t':
          printf("\\t");
          break;
        case '\0':
          printf("\\0");
          break;
        case '\\':
          printf("\\\\");
          break;
        case '"':
          printf("\\\"");
          break;
        default:
          if (ch >= 32 && ch < 127)
            printf("%c", ch);
          else
            printf("\\x%02x", ch);
          break;
        }
      }
      printf("\";\n");
    }
  }

  if (ast.data.count > 0 && ast.code.count > 0) {
    printf("\n");
  }

  for (size_t i = 0; i < ast.code.count; ++i) {
    awsm_ast_code c = ast.code.items[i];
    printf("code.%.*s {\n", (int)c.name.count, c.name.items);
    for (size_t j = 0; j < c.insn.count; ++j) {
      awsm_ast_insn ins = c.insn.items[j];
      const char * mnem = (ins.insn >= 0 && ins.insn <= AWSM_INSN_INT)
                              ? awsm_insn_names[ins.insn]
                              : "???";
      printf("  %s", mnem);
      for (size_t k = 0; k < ins.info.count; ++k) {
        printf(k == 0 ? " " : ", ");
        awsm_ast_insn_info op = ins.info.items[k];
        switch (op.type) {
        case AWSM_AST_INSN_IMM:
          printf("%u", op.i.imm);
          break;
        case AWSM_AST_INSN_REG: {
          const char * rname = (op.i.reg >= 0 && op.i.reg <= AWSM_INSN_IP)
                                   ? awsm_reg_names[op.i.reg]
                                   : "r?";
          printf("%s", rname);
          break;
        }
        case AWSM_AST_INSN_LAB:
          printf("%s.%.*s", op.i.lab.code ? "code" : "data",
                 (int)op.i.lab.buf.count, op.i.lab.buf.items);
          break;
        }
      }
      printf(";\n");
    }
    printf("}\n");
    if (i + 1 < ast.code.count) {
      printf("\n");
    }
  }

  awsm_cpu cpu = {.ast = ast,
                  .arena = &immortal,
                  .status = 0,
                  .reg[AWSM_INSN_SP] = INT16_MAX};
  awsm_cpu_lnk(&cpu);
  awsm_cpu_run(&cpu);

#ifdef AWSM_DEBUG
  arena_free(&immortal);
#endif

  return cpu.status;
}
