#ifdef AWSM_VID
  #include "fenster.h"
#endif

#include <stdint.h>
#include <string.h>

#include "ast.h"
#include "cpu.h"
#include "insn.h"
#include "util.h"

#ifdef AWSM_VID
  #ifndef AWSM_CPU_FPS
    #define AWSM_CPU_FPS 60
  #endif

  #define AWSM_CPU_TARGMS (1000 / (AWSM_CPU_FPS))
#endif

void awsm_cpu_lnk(awsm_cpu * cpu) {
  for (uint16_t i = 0; i < cpu->ast.code.count; i++) {
    awsm_ast_code code = cpu->ast.code.items[i];
    arena_da_append(
        cpu->arena, &cpu->syms,
        ((awsm_cpu_sym){
            .code = true, .addr = i, .hash = code.hash, .name = code.name}));
  }

  cpu->ram = arena_alloc(cpu->arena, AWSM_CPU_RAM);
  memset(cpu->ram, 0, AWSM_CPU_RAM);

  for (uint16_t i = 0; i < cpu->ast.data.count; i++) {
    awsm_ast_data data = cpu->ast.data.items[i];
    uint16_t oa = cpu->reg[AWSM_INSN_SP];

    if (data.number) {
      cpu->ram[cpu->reg[AWSM_INSN_SP]++] = data.info.num & 0xFF;
      cpu->ram[cpu->reg[AWSM_INSN_SP]++] = (data.info.num >> 8) & 0xFF;
    } else {
      for (uint16_t j = 0; j < data.info.str.count; j++)
        cpu->ram[cpu->reg[AWSM_INSN_SP]++] = data.info.str.items[j];
    }

    arena_da_append(
        cpu->arena, &cpu->syms,
        ((awsm_cpu_sym){.addr = oa, .name = data.name, .hash = data.hash}));
  }
}

void awsm_cpu_run(awsm_cpu * cpu) {
  awsm_info("cpu: came into existence");
  chars main = {
      .items = "main", .count = sizeof("main"), .capacity = sizeof("main")};

  cpu->reg[AWSM_INSN_BP] = awsm_cpu_getcod(
      cpu, awsm_fnv1a64(main),
      ((awsm_tok_location){.file = "<global>", .line = 0, .col = 0}), main);

  while (true) {
    awsm_ast_code code = cpu->ast.code.items[cpu->reg[AWSM_INSN_BP]];
    if (cpu->reg[AWSM_INSN_IP] >= code.insn.count) {
      if (code.insn.count > 0) {
        awsm_ast_insn last = code.insn.items[code.insn.count - 1];
        awsm_fatalf("cpu[%s:%zu:%zu]: advanced too far without exit",
                    last.loc.file, last.loc.line, last.loc.col);
      } else
        awsm_fatalf("cpu[%s:%zu:%zu]: entered empty block without exit",
                    code.loc.file, code.loc.line, code.loc.col);
    }

    awsm_ast_insn insn = code.insn.items[cpu->reg[AWSM_INSN_IP]++];
    awsm_ast_insn_info * args = insn.info.items;

    switch (insn.insn) {
    case AWSM_INSN_LOD:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] = cpu->ram[awsm_cpu_getval(cpu, insn, 1) +
                                         awsm_cpu_getval(cpu, insn, 2)];
      break;
    case AWSM_INSN_STR:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_ANY, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->ram[awsm_cpu_getval(cpu, insn, 0) + awsm_cpu_getval(cpu, insn, 1)] =
          awsm_cpu_getval(cpu, insn, 2);
      break;
    case AWSM_INSN_ADD:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, insn, 1) + awsm_cpu_getval(cpu, insn, 2);
      break;
    case AWSM_INSN_SUB:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, insn, 1) - awsm_cpu_getval(cpu, insn, 2);
      break;
    case AWSM_INSN_MUL:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, insn, 1) * awsm_cpu_getval(cpu, insn, 2);
      break;
    case AWSM_INSN_DIV:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_REG,
                      AWSM_AST_INSN_ANY, AWSM_AST_INSN_ANY);
      if (!awsm_cpu_getval(cpu, insn, 3))
        awsm_fatalf("cpu[%s:%zu:%zu]: division by 0", insn.loc.file,
                    insn.loc.line, insn.loc.col);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, insn, 2) / awsm_cpu_getval(cpu, insn, 3);
      cpu->reg[args[1].i.reg] =
          awsm_cpu_getval(cpu, insn, 2) % awsm_cpu_getval(cpu, insn, 3);
      break;
    case AWSM_INSN_SHF:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      uint16_t src1 = awsm_cpu_getval(cpu, insn, 1);
      int16_t src2 = awsm_cpu_getval(cpu, insn, 2);
      cpu->reg[args[0].i.reg] = src2 <= -16 || src2 >= 16 ? 0
                                : src2 < 0 ? (uint16_t)(src1 << -src2)
                                           : (uint16_t)(src1 >> src2);
      break;
    case AWSM_INSN_AND:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, insn, 1) & awsm_cpu_getval(cpu, insn, 2);
      break;
    case AWSM_INSN_ORR:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, insn, 1) | awsm_cpu_getval(cpu, insn, 2);
      break;
    case AWSM_INSN_XOR:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, insn, 1) ^ awsm_cpu_getval(cpu, insn, 2);
      break;
    case AWSM_INSN_EQQ:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, insn, 1) == awsm_cpu_getval(cpu, insn, 2);
      break;
    case AWSM_INSN_LTU:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, insn, 1) < awsm_cpu_getval(cpu, insn, 2);
      break;
    case AWSM_INSN_LTS:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] = (int16_t)awsm_cpu_getval(cpu, insn, 1) <
                                (int16_t)awsm_cpu_getval(cpu, insn, 2);
      break;
    case AWSM_INSN_JIZ:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_ANY, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      if (!awsm_cpu_getval(cpu, insn, 0)) {
        cpu->reg[AWSM_INSN_BP] = awsm_cpu_getjmp(cpu, insn, 1);
        cpu->reg[AWSM_INSN_IP] = awsm_cpu_getval(cpu, insn, 2);
      }
      break;
    case AWSM_INSN_JNZ:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_ANY, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      if (awsm_cpu_getval(cpu, insn, 0)) {
        cpu->reg[AWSM_INSN_BP] = awsm_cpu_getjmp(cpu, insn, 1);
        cpu->reg[AWSM_INSN_IP] = awsm_cpu_getval(cpu, insn, 2);
      }
      break;
    case AWSM_INSN_INT:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_ANY);
      uint16_t val = awsm_cpu_getval(cpu, insn, 0);
      switch (val) {
      case AWSM_INSN_EXIT:
        cpu->status = cpu->reg[AWSM_INSN_R0];
        goto die;
      case AWSM_INSN_XGET:
      case AWSM_INSN_ZGET: {
        bool x = val == AWSM_INSN_XGET;
        uint16_t len = 0;

        if (cpu->reg[AWSM_INSN_R2] > 0) {
          int ch = EOF;
          uint16_t max =
              x ? cpu->reg[AWSM_INSN_R2] : cpu->reg[AWSM_INSN_R2] - 1;
          while (
              len < max &&
              (ch = fgetc(cpu->args.files.items[cpu->reg[AWSM_INSN_R0]].fp)) !=
                  EOF &&
              ch != '\n') {
            cpu->ram[(uint16_t)(cpu->reg[AWSM_INSN_R1] + len)] = (uint16_t)ch;
            len++;
          }

          if (!x)
            cpu->ram[(uint16_t)(cpu->reg[AWSM_INSN_R1] + len)] = '\0';
        }

        if (x)
          cpu->reg[AWSM_INSN_R4] = len;

        break;
      }
      case AWSM_INSN_XPUT:
      case AWSM_INSN_ZPUT: {
        bool x = val == AWSM_INSN_XPUT;
        uint16_t a = cpu->reg[AWSM_INSN_R1];
        for (;
             x ? (uint16_t)(a - cpu->reg[AWSM_INSN_R1]) < cpu->reg[AWSM_INSN_R2]
               : cpu->ram[a];
             a++)
          fputc(cpu->ram[a], cpu->args.files.items[cpu->reg[AWSM_INSN_R0]].fp);
        if (x)
          cpu->reg[AWSM_INSN_R4] = a;

        fflush(cpu->args.files.items[cpu->reg[AWSM_INSN_R0]].fp);
        break;
      }
#ifdef AWSM_VID
      case AWSM_INSN_INIX:
      case AWSM_INSN_INIT:
        if (cpu->vid.buf)
          awsm_fatalf(
              "cpu[%s:%zu:%zu]: tried to initialize graphics but already did",
              insn.loc.file, insn.loc.line, insn.loc.col);

        bool x = val == AWSM_INSN_INIX;

        cpu->vid.buf = arena_alloc(
            cpu->arena, AWSM_CPU_RWIDTH * AWSM_CPU_RHEIGHT * sizeof(uint32_t));

        if (fenster_open(&cpu->vid))
          awsm_fatalf("cpu[%s:%zu:%zu]: failed to init graphics", insn.loc.file,
                      insn.loc.line, insn.loc.col);

        for (int i = 0; i < 256; i++) {
          uint8_t * p = x ? (cpu->ram + cpu->reg[AWSM_INSN_R0] + i * 3) : NULL;
          uint32_t r = p ? p[0] : (i >> 5) * 255 / 7;
          uint32_t g = p ? p[1] : ((i >> 2) & 7) * 255 / 7;
          uint32_t b = p ? p[2] : (i & 3) * 85;
          cpu->palette[i] = (r << 16) | (g << 8) | b;
        }

        awsm_debug("cpu: birthed graphics");

        break;
      case AWSM_INSN_REND:
        if (!cpu->vid.buf)
          awsm_fatalf(
              "cpu[%s:%zu:%zu]: tried to render graphics but didn't initialize",
              insn.loc.file, insn.loc.line, insn.loc.col);

        for (int y = 0; y < AWSM_CPU_HEIGHT; y++) {
          uint8_t * src_row = (cpu->ram + AWSM_CPU_WIDTH * AWSM_CPU_HEIGHT) +
                              (y * AWSM_CPU_WIDTH);
          int dst_y = y * AWSM_CPU_SCALE;

          for (int x = 0; x < AWSM_CPU_WIDTH; x++) {
            uint32_t color = cpu->palette[src_row[x]];
            int dst_x = x * AWSM_CPU_SCALE;

            for (int dy = 0; dy < AWSM_CPU_SCALE; dy++) {
              uint32_t * dst_row =
                  cpu->vid.buf + ((dst_y + dy) * AWSM_CPU_RWIDTH) + dst_x;
              for (int dx = 0; dx < AWSM_CPU_SCALE; dx++)
                dst_row[dx] = color;
            }
          }
        }

        if (fenster_loop(&cpu->vid))
          goto die;

        cpu->reg[AWSM_INSN_V2] = 0;
        if (cpu->vid.keys['W'] || cpu->vid.keys['\x11'])
          cpu->reg[AWSM_INSN_V2] |= AWSM_CPU_W;
        if (cpu->vid.keys['A'] || cpu->vid.keys['\x14'])
          cpu->reg[AWSM_INSN_V2] |= AWSM_CPU_A;
        if (cpu->vid.keys['S'] || cpu->vid.keys['\x12'])
          cpu->reg[AWSM_INSN_V2] |= AWSM_CPU_S;
        if (cpu->vid.keys['D'] || cpu->vid.keys['\x13'])
          cpu->reg[AWSM_INSN_V2] |= AWSM_CPU_D;
        if (cpu->vid.keys['\n'])
          cpu->reg[AWSM_INSN_V2] |= AWSM_CPU_ENT;
        if (cpu->vid.keys[' '])
          cpu->reg[AWSM_INSN_V2] |= AWSM_CPU_SPC;
        if (cpu->vid.keys['\t'])
          cpu->reg[AWSM_INSN_V2] |= AWSM_CPU_TAB;
        if (cpu->vid.keys['\b'])
          cpu->reg[AWSM_INSN_V2] |= AWSM_CPU_BAK;
        if (cpu->vid.keys['\x1b'])
          goto die;

        int64_t now = fenster_time();
        int64_t elapsed = now - cpu->last_frame;
        if (cpu->last_frame && elapsed < AWSM_CPU_TARGMS)
          fenster_sleep(AWSM_CPU_TARGMS - elapsed);
        cpu->last_frame = fenster_time();

        break;
#else
      case AWSM_INSN_INIX:
      case AWSM_INSN_INIT:
      case AWSM_INSN_REND:
        awsm_fatalf(
            "cpu[%s:%zu:%zu]: this build of awsm does not support graphics",
            insn.loc.file, insn.loc.line, insn.loc.col);
#endif
      case AWSM_INSN_DBUG:
        awsm_debugf(
            "cpu[%s:%zu:%zu]: encountered debug interrupt, dumping "
            "data:\n\tr0 = %u\n\tr1 = %u\n\tr2 = %u\n\tr3 = %u\n\tr4 = "
            "%u\n\tr5 = %u\n\tr6 = %u\n\tr7 = %u\n\tr8 = %u\n\tr9 = %u\n\tv0 "
            "= %u\n\tv1 = %u\n\tv2 = %u\n\tbp = %u\n\tip = %u\n\tsp = %u",
            insn.loc.file, insn.loc.line, insn.loc.col, cpu->reg[AWSM_INSN_R0],
            cpu->reg[AWSM_INSN_R1], cpu->reg[AWSM_INSN_R2],
            cpu->reg[AWSM_INSN_R3], cpu->reg[AWSM_INSN_R4],
            cpu->reg[AWSM_INSN_R5], cpu->reg[AWSM_INSN_R6],
            cpu->reg[AWSM_INSN_R7], cpu->reg[AWSM_INSN_R8],
            cpu->reg[AWSM_INSN_R9], cpu->reg[AWSM_INSN_V0],
            cpu->reg[AWSM_INSN_V1], cpu->reg[AWSM_INSN_V2],
            cpu->reg[AWSM_INSN_BP], cpu->reg[AWSM_INSN_IP],
            cpu->reg[AWSM_INSN_SP]);
        break;
      default:
        awsm_fatalf("cpu[%s:%zu:%zu]: invalid interrupt: %u", insn.loc.file,
                    insn.loc.line, insn.loc.col, val);
      }
      break;
    default:
      awsm_fatal("invariant reached");
    }
  }

die:
#ifdef AWSM_VID
  if (cpu->vid.buf) {
    fenster_close(&cpu->vid);
    awsm_debug("cpu: killed graphics");
  }
#endif

  awsm_infof("cpu: died with exit code %d", cpu->status);
  return;
}
