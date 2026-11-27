#ifndef AWSM_CPU_H
#define AWSM_CPU_H

#include <stdbool.h>

#include "arg.h"
#include "ast.h"
#include "util.h"

#define AWSM_CPU_WIDTH 256
#define AWSM_CPU_HEIGHT 128
#define AWSM_CPU_RAM (AWSM_CPU_WIDTH * AWSM_CPU_HEIGHT * 2)

#ifdef AWSM_VID
  #ifndef FENSTER_HEADER
    #define FENSTER_HEADER
  #endif

  #include "fenster.h"

  #ifndef AWSM_CPU_SCALE
    #define AWSM_CPU_SCALE 4
  #endif

  #define AWSM_CPU_RWIDTH (AWSM_CPU_WIDTH * AWSM_CPU_SCALE)
  #define AWSM_CPU_RHEIGHT (AWSM_CPU_HEIGHT * AWSM_CPU_SCALE)
#endif

typedef struct awsm_cpu_sym {
  chars name;
  uint64_t hash;
  uint16_t addr;
  bool code;
} awsm_cpu_sym;

ARENA_STUB(awsm_cpu_sym)

typedef enum awsm_cpu_action {
  AWSM_CPU_W = 1 << 0,
  AWSM_CPU_A = 1 << 1,
  AWSM_CPU_S = 1 << 2,
  AWSM_CPU_D = 1 << 3,
  AWSM_CPU_ENT = 1 << 4,
  AWSM_CPU_SPC = 1 << 5,
  AWSM_CPU_TAB = 1 << 6,
  AWSM_CPU_BAK = 1 << 7,
} awsm_cpu_action;

typedef struct awsm_cpu {
  awsm_cpu_syms syms;
  awsm_args args;
  awsm_ast ast;

  uint8_t * ram;
  uint16_t reg[16];
  int64_t last_frame;

  Arena * arena;
  int status;

#ifdef AWSM_VID
  struct fenster vid;
  uint32_t palette[256];
#endif
} awsm_cpu;

void awsm_cpu_lnk(awsm_cpu * cpu);

void awsm_cpu_run(awsm_cpu * cpu);

static inline uint16_t awsm_cpu_resolv(awsm_cpu * cpu, uint64_t hash, bool code,
                                       awsm_tok_location loc, chars name) {
  for (uint16_t i = 0; i < cpu->syms.count; i++) {
    awsm_cpu_sym sym = cpu->syms.items[i];
    if (sym.code == code && sym.name.count == name.count && sym.hash == hash)
      return sym.addr;
  }

  awsm_fatalf("cpu[%s:%zu:%zu]: failed to resolve %s symbol:\n\t\t%.*s",
              loc.file, loc.line, loc.col, code ? "code" : "data", name.count,
              name.items);
}

static inline uint16_t awsm_cpu_getcod(awsm_cpu * cpu, uint64_t hash,
                                       awsm_tok_location loc, chars name) {
  return awsm_cpu_resolv(cpu, hash, true, loc, name);
}

static inline uint16_t awsm_cpu_getdat(awsm_cpu * cpu, uint64_t hash,
                                       awsm_tok_location loc, chars name) {
  return awsm_cpu_resolv(cpu, hash, false, loc, name);
}

static inline void awsm_cpu__ensure(awsm_ast_insn insn, size_t n,
                                    const awsm_ast_insn_type * t) {
  if (insn.insn != AWSM_INSN_INT && insn.info.count != n)
    awsm_fatalf("cpu[%s:%zu:%zu]: invalid operand count: expected %zu, got %zu",
                insn.loc.file, insn.loc.line, insn.loc.col, n, insn.info.count);

  for (size_t i = 0; i < n; i++) {
    if ((insn.info.items[i].type & t[i]) == 0) {
      awsm_fatalf("cpu[%s:%zu:%zu]: operand %zu: expected mask 0x%x, got 0x%x",
                  insn.loc.file, insn.loc.line, insn.loc.col, i, t[i],
                  insn.info.items[i].type);
    }
  }
}

#define awsm_cpu_ensure(insn, ...)                                             \
  do {                                                                         \
    const awsm_ast_insn_type _args[] = {0, __VA_ARGS__};                       \
    awsm_cpu__ensure((insn), (sizeof(_args) / sizeof(_args[0])) - 1,           \
                     _args + 1);                                               \
  } while (0)

static inline uint16_t awsm_cpu_getval(awsm_cpu * cpu, awsm_ast_insn insn,
                                       size_t idx) {
  const awsm_ast_insn_info * info = &insn.info.items[idx];

  switch (info->type) {
  case AWSM_AST_INSN_IMM:
    return (uint16_t)info->i.imm;
  case AWSM_AST_INSN_REG:
    return (uint16_t)cpu->reg[info->i.reg];
  case AWSM_AST_INSN_LAB:
    return (uint16_t)(info->i.lab.code
                          ? awsm_cpu_getcod(cpu, info->i.lab.hash, insn.loc,
                                            info->i.lab.buf)
                          : awsm_cpu_getdat(cpu, info->i.lab.hash, insn.loc,
                                            info->i.lab.buf));
  default:
    awsm_fatal("cpu: invariant reached");
    return 0;
  }
}

static inline uint16_t awsm_cpu_getjmp(awsm_cpu * cpu, awsm_ast_insn insn,
                                       size_t idx) {
  const awsm_ast_insn_info * info = &insn.info.items[idx];
  switch (info->type) {
  case AWSM_AST_INSN_IMM:
    return (uint16_t)info->i.imm;
  case AWSM_AST_INSN_REG:
    return (uint16_t)cpu->reg[info->i.reg];
  case AWSM_AST_INSN_LAB:
    if (info->i.lab.code)
      return (uint16_t)awsm_cpu_getcod(cpu, info->i.lab.hash, insn.loc,
                                       info->i.lab.buf);
  default:
    awsm_fatal("cpu: invariant reached");
    return 0;
  }
}

#endif
