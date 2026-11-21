#include "cpu.h"

#include <SDL3/SDL.h>

#include "ast.h"
#include "insn.h"
#include "util.h"

void awsm_cpu_lnk(awsm_cpu * cpu) {
  for (uint16_t i = 0; i < cpu->ast.code.count; i++) {
    awsm_ast_code code = cpu->ast.code.items[i];
    arena_da_append(
        cpu->arena, &cpu->syms,
        ((awsm_cpu_sym){
            .code = true, .addr = i, .hash = code.hash, .name = code.name}));
  }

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

static inline uint16_t awsm_cpu_resolv(awsm_cpu * cpu, size_t count,
                                       uint64_t hash, bool code) {
  for (uint16_t i = 0; i < cpu->syms.count; i++) {
    awsm_cpu_sym sym = cpu->syms.items[i];
    if (sym.code == code && sym.name.count == count && sym.hash == hash)
      return sym.addr;
  }

  awsm_fatalf("cpu: failed to resolve %s symbol with hash:\n\t\t%llu",
              code ? "code" : "data", (unsigned long long)hash);
}

#define awsm_cpu_getcod(cpu, count, hash)                                      \
  awsm_cpu_resolv((cpu), (count), (hash), true)
#define awsm_cpu_getdat(cpu, count, hash)                                      \
  awsm_cpu_resolv((cpu), (count), (hash), false)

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
  awsm_cpu__ensure((insn),                                                     \
                   (sizeof((const awsm_ast_insn_type[]){0, __VA_ARGS__}) /     \
                    sizeof(awsm_ast_insn_type)) -                              \
                       1,                                                      \
                   ((const awsm_ast_insn_type[]){0, __VA_ARGS__}) + 1)

#define awsm_cpu_getval(cpu, info)                                             \
  ((uint16_t)((info).type == AWSM_AST_INSN_IMM   ? (info).i.imm                \
              : (info).type == AWSM_AST_INSN_REG ? (cpu)->reg[(info).i.reg]    \
              : (info).type == AWSM_AST_INSN_LAB                               \
                  ? ((info).i.lab.code                                         \
                         ? awsm_cpu_getcod((cpu), (info).i.lab.buf.count,      \
                                           (info).i.lab.hash)                  \
                         : awsm_cpu_getdat((cpu), (info).i.lab.buf.count,      \
                                           (info).i.lab.hash))                 \
                  : (awsm_fatal("cpu: invariant reached"), (uint16_t)0)))

#define awsm_cpu_getjmp(cpu, info)                                             \
  ((uint16_t)((info).type == AWSM_AST_INSN_IMM   ? (info).i.imm                \
              : (info).type == AWSM_AST_INSN_REG ? (cpu)->reg[(info).i.reg]    \
              : (info).type == AWSM_AST_INSN_LAB && (info).i.lab.code          \
                  ? awsm_cpu_getcod((cpu), (info).i.lab.buf.count,             \
                                    (info).i.lab.hash)                         \
                  : (awsm_fatal("cpu: invalid jump target"), (uint16_t)0)))

#define awsm_cpu_sc2ev(sc)                                                     \
  ((sc) == SDL_SCANCODE_W        ? AWSM_CPU_W                                  \
   : (sc) == SDL_SCANCODE_S      ? AWSM_CPU_A                                  \
   : (sc) == SDL_SCANCODE_A      ? AWSM_CPU_S                                  \
   : (sc) == SDL_SCANCODE_D      ? AWSM_CPU_D                                  \
   : (sc) == SDL_SCANCODE_RETURN ? AWSM_CPU_ENT                                \
   : ((sc) == SDL_SCANCODE_LSHIFT || (sc) == SDL_SCANCODE_RSHIFT)              \
       ? AWSM_CPU_SHF                                                          \
   : (sc) == SDL_SCANCODE_TAB       ? AWSM_CPU_TAB                             \
   : (sc) == SDL_SCANCODE_BACKSPACE ? AWSM_CPU_BAK                             \
                                    : 0)

void awsm_cpu_run(awsm_cpu * cpu) {
  cpu->reg[AWSM_INSN_BP] =
      awsm_cpu_getcod(cpu, sizeof("main"),
                      awsm_fnv1a64((chars){.items = "main",
                                           .count = sizeof("main"),
                                           .capacity = sizeof("main")}));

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
      cpu->reg[args[0].i.reg] = cpu->ram[awsm_cpu_getval(cpu, args[1]) +
                                         awsm_cpu_getval(cpu, args[2])];
      break;
    case AWSM_INSN_STR:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->ram[awsm_cpu_getval(cpu, args[0]) + awsm_cpu_getval(cpu, args[1])] =
          awsm_cpu_getval(cpu, args[2]);
      break;
    case AWSM_INSN_ADD:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, args[1]) + awsm_cpu_getval(cpu, args[2]);
      break;
    case AWSM_INSN_SUB:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, args[1]) - awsm_cpu_getval(cpu, args[2]);
      break;
    case AWSM_INSN_MUL:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, args[1]) * awsm_cpu_getval(cpu, args[2]);
      break;
    case AWSM_INSN_DIV:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_REG,
                      AWSM_AST_INSN_ANY, AWSM_AST_INSN_ANY);
      if (!awsm_cpu_getval(cpu, args[3]))
        awsm_fatalf("cpu[%s:%zu:%zu]: division by 0", insn.loc.file,
                    insn.loc.line, insn.loc.col);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, args[2]) / awsm_cpu_getval(cpu, args[3]);
      cpu->reg[args[1].i.reg] =
          awsm_cpu_getval(cpu, args[2]) % awsm_cpu_getval(cpu, args[3]);
      break;
    case AWSM_INSN_SHF:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      uint16_t src1 = awsm_cpu_getval(cpu, args[1]);
      int16_t src2 = awsm_cpu_getval(cpu, args[2]);
      cpu->reg[args[0].i.reg] = src2 <= -16 || src2 >= 16 ? 0
                                : src2 < 0 ? (uint16_t)(src1 << -src2)
                                           : (uint16_t)(src1 >> src2);
      break;
    case AWSM_INSN_AND:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, args[1]) & awsm_cpu_getval(cpu, args[2]);
      break;
    case AWSM_INSN_ORR:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, args[1]) | awsm_cpu_getval(cpu, args[2]);
      break;
    case AWSM_INSN_XOR:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, args[1]) ^ awsm_cpu_getval(cpu, args[2]);
      break;
    case AWSM_INSN_EQQ:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, args[1]) == awsm_cpu_getval(cpu, args[2]);
      break;
    case AWSM_INSN_LTU:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] =
          awsm_cpu_getval(cpu, args[1]) < awsm_cpu_getval(cpu, args[2]);
      break;
    case AWSM_INSN_LTS:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_REG, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      cpu->reg[args[0].i.reg] = (int16_t)awsm_cpu_getval(cpu, args[1]) <
                                (int16_t)awsm_cpu_getval(cpu, args[2]);
      break;
    case AWSM_INSN_JIZ:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_ANY, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      if (!awsm_cpu_getval(cpu, args[0])) {
        cpu->reg[AWSM_INSN_BP] = awsm_cpu_getjmp(cpu, args[1]);
        cpu->reg[AWSM_INSN_IP] = awsm_cpu_getval(cpu, args[2]);
      }
      break;
    case AWSM_INSN_JNZ:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_ANY, AWSM_AST_INSN_ANY,
                      AWSM_AST_INSN_ANY);
      if (awsm_cpu_getval(cpu, args[0])) {
        cpu->reg[AWSM_INSN_BP] = awsm_cpu_getjmp(cpu, args[1]);
        cpu->reg[AWSM_INSN_IP] = awsm_cpu_getval(cpu, args[2]);
      }
      break;
    case AWSM_INSN_INT:
      awsm_cpu_ensure(insn, AWSM_AST_INSN_ANY);
      switch (awsm_cpu_getval(cpu, args[0])) {
      case AWSM_INSN_EXIT:
        cpu->status = cpu->reg[AWSM_INSN_R0];
        goto die;
      case AWSM_INSN_ZGET: {
        uint16_t addr = cpu->reg[AWSM_INSN_R2];
        uint16_t max = cpu->reg[AWSM_INSN_R3];
        uint16_t len = 0;

        if (max > 0) {
          int ch = EOF;
          while (
              len < max - 1 &&
              (ch = fgetc(cpu->args.files.items[cpu->reg[AWSM_INSN_R1]].fp)) !=
                  EOF &&
              ch != '\n') {
            cpu->ram[addr + len] = (uint16_t)ch;
            len++;
          }
          cpu->ram[addr + len] = '\0';
        }

        cpu->reg[AWSM_INSN_R0] = len;
        break;
      }
      case AWSM_INSN_ZPUT: {
        for (uint16_t a = cpu->reg[AWSM_INSN_R1]; cpu->ram[a]; a++)
          fputc(cpu->ram[a], cpu->args.files.items[cpu->reg[AWSM_INSN_R0]].fp);
        break;
      }
      case AWSM_INSN_INIT:
        if (cpu->window)
          break;

        if (!SDL_Init(SDL_INIT_VIDEO))
          awsm_fatalf("cpu: failed to init sdl3:\n\t\t%s", SDL_GetError());

        int scale = 4;
        SDL_Rect usable;
        SDL_DisplayID disp = SDL_GetPrimaryDisplay();
        if (disp && SDL_GetDisplayUsableBounds(disp, &usable)) {
          int sx = usable.w / 256;
          int sy = usable.h / 128;
          int max_scale = (sx < sy) ? sx : sy;
          if (max_scale > 1)
            scale = max_scale - 1;
        }

        if (!SDL_CreateWindowAndRenderer(
                "AWSM Window (256x128, 8-bit RGB332)", 256 * scale, 128 * scale,
                SDL_WINDOW_RESIZABLE, &cpu->window, &cpu->rend))
          awsm_fatalf("cpu: failed to create sdl3 window and renderer:\n\t\t%s",
                      SDL_GetError());

        if (!SDL_SetRenderLogicalPresentation(
                cpu->rend, 256, 128, SDL_LOGICAL_PRESENTATION_INTEGER_SCALE))
          awsm_fatalf(
              "cpu: failed to set sdl3 renderer logical presentation:\n\t\t%s",
              SDL_GetError());

        if (!(cpu->text =
                  SDL_CreateTexture(cpu->rend, SDL_PIXELFORMAT_RGB332,
                                    SDL_TEXTUREACCESS_STREAMING, 256, 128)))
          awsm_fatalf("cpu: failed to create sdl3 texture:\n\t\t%s",
                      SDL_GetError());

        if (!SDL_SetTextureScaleMode(cpu->text, SDL_SCALEMODE_NEAREST))
          awsm_fatalf("cpu: failed to set sdl3 texture scale mode:\n\t\t%s",
                      SDL_GetError());

        break;

      case AWSM_INSN_REND:
        if (!cpu->window)
          break;

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
          switch (event.type) {
          case SDL_EVENT_QUIT:
            goto die;
          case SDL_EVENT_KEY_DOWN: {
            uint16_t bit = awsm_cpu_sc2ev(event.key.scancode);
            if (event.key.repeat || !bit)
              break;
            cpu->reg[AWSM_INSN_V2] |= bit;
            break;
          }
          case SDL_EVENT_KEY_UP: {
            uint16_t bit = awsm_cpu_sc2ev(event.key.scancode);
            if (event.key.repeat || !bit)
              break;
            cpu->reg[AWSM_INSN_V2] &= ~bit;
            break;
          }
          default:
            break;
          }
        }

        if (!SDL_UpdateTexture(cpu->text, NULL, cpu->ram + 32768, 256))
          awsm_fatalf("cpu: failed to update sdl3 texture:\n\t\t%s",
                      SDL_GetError());
        if (!SDL_RenderClear(cpu->rend))
          awsm_fatalf("cpu: failed to clear sdl3 renderer:\n\t\t%s",
                      SDL_GetError());
        if (!SDL_RenderTexture(cpu->rend, cpu->text, NULL, NULL))
          awsm_fatalf("cpu: failed to render sdl3 texture:\n\t\t%s",
                      SDL_GetError());
        if (!SDL_RenderPresent(cpu->rend))
          awsm_fatalf("cpu: failed to present sdl3 renderer:\n\t\t%s",
                      SDL_GetError());

        static uint64_t last_tick = 0;
        uint64_t now = SDL_GetTicks();
        uint64_t elapsed = now - last_tick;
        if (last_tick != 0 && elapsed < 16)
          SDL_Delay(16 - elapsed);
        last_tick = SDL_GetTicks();
        break;
      case AWSM_INSN_DBUG:
        clog(clog_debug,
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
                    insn.loc.line, insn.loc.col, awsm_cpu_getval(cpu, args[0]));
      }
      break;
    default:
      awsm_fatal("invariant reached");
    }
  }

die:
  if (cpu->window) {
    SDL_DestroyTexture(cpu->text);
    SDL_DestroyRenderer(cpu->rend);
    SDL_DestroyWindow(cpu->window);
    SDL_Quit();
  }

  return;
}
