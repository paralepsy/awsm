#include "cpu.h"

#include <stdint.h>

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

#ifdef AWSM_SDL
static inline uint16_t awsm_cpu_sc2ev(SDL_Scancode sc) {
  switch (sc) {
  case SDL_SCANCODE_W:
    return AWSM_CPU_W;
  case SDL_SCANCODE_A:
    return AWSM_CPU_A;
  case SDL_SCANCODE_S:
    return AWSM_CPU_S;
  case SDL_SCANCODE_D:
    return AWSM_CPU_D;
  case SDL_SCANCODE_RETURN:
    return AWSM_CPU_ENT;
  case SDL_SCANCODE_LSHIFT:
  case SDL_SCANCODE_RSHIFT:
    return AWSM_CPU_SHF;
  case SDL_SCANCODE_TAB:
    return AWSM_CPU_TAB;
  case SDL_SCANCODE_BACKSPACE:
    return AWSM_CPU_BAK;
  default:
    return 0;
  }
}
#endif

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
        break;
      }
#ifdef AWSM_SDL
      case AWSM_INSN_INIX:
      case AWSM_INSN_INIT:
        if (cpu->window)
          awsm_fatalf(
              "cpu[%s:%zu:%zu]: tried to initialize graphics but already did",
              insn.loc.file, insn.loc.line, insn.loc.col);

        bool x = val == AWSM_INSN_INIX;

        if (!SDL_Init(SDL_INIT_VIDEO))
          awsm_fatalf("cpu[%s:%zu:%zu]: failed to init sdl3:\n\t\t%s",
                      insn.loc.file, insn.loc.line, insn.loc.col,
                      SDL_GetError());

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
                x ? "AWSM Window (256x128, 8-bit Indexed)"
                  : "AWSM Window (256x128, 8-bit RGB332)",
                256 * scale, 128 * scale, SDL_WINDOW_RESIZABLE, &cpu->window,
                &cpu->rend))
          awsm_fatalf("cpu[%s:%zu:%zu]: failed to create sdl3 window and "
                      "renderer:\n\t\t%s",
                      insn.loc.file, insn.loc.line, insn.loc.col,
                      SDL_GetError());

        if (!SDL_SetRenderLogicalPresentation(
                cpu->rend, 256, 128, SDL_LOGICAL_PRESENTATION_INTEGER_SCALE))
          awsm_fatalf("cpu[%s:%zu:%zu]: failed to set sdl3 renderer logical "
                      "presentation:\n\t\t%s",
                      insn.loc.file, insn.loc.line, insn.loc.col,
                      SDL_GetError());

        if (!(cpu->text = SDL_CreateTexture(
                  cpu->rend,
                  x ? SDL_PIXELFORMAT_INDEX8 : SDL_PIXELFORMAT_RGB332,
                  SDL_TEXTUREACCESS_STREAMING, 256, 128)))
          awsm_fatalf("cpu[%s:%zu:%zu]: failed to create sdl3 texture:\n\t\t%s",
                      insn.loc.file, insn.loc.line, insn.loc.col,
                      SDL_GetError());

        if (!SDL_SetTextureScaleMode(cpu->text, SDL_SCALEMODE_NEAREST))
          awsm_fatalf(
              "cpu[%s:%zu:%zu]: failed to set sdl3 texture scale mode:\n\t\t%s",
              insn.loc.file, insn.loc.line, insn.loc.col, SDL_GetError());

        if (x) {
          SDL_Palette * pal = SDL_CreatePalette(256);
          if (!pal)
            awsm_fatalf(
                "cpu[%s:%zu:%zu]: failed to create sdl3 palette:\n\t\t%s",
                insn.loc.file, insn.loc.line, insn.loc.col, SDL_GetError());

          uint16_t start = cpu->reg[AWSM_INSN_R0];
          SDL_Color colors[256];

          for (int i = 0; i < 256; i++) {
            uint8_t c = cpu->ram[start + i];
            colors[i] = (SDL_Color){.r = ((c >> 5) & 0x07) * 255 / 7,
                                    .g = ((c >> 2) & 0x07) * 255 / 7,
                                    .b = (c & 0x03) * 85,
                                    .a = 255};
          }

          if (!SDL_SetPaletteColors(pal, colors, 0, 256))
            awsm_fatalf(
                "cpu[%s:%zu:%zu]: failed to set sdl3 palette colors:\n\t\t%s",
                insn.loc.file, insn.loc.line, insn.loc.col, SDL_GetError());

          if (!SDL_SetTexturePalette(cpu->text, pal))
            awsm_fatalf(
                "cpu[%s:%zu:%zu]: failed to set sdl3 texture palette:\n\t\t%s",
                insn.loc.file, insn.loc.line, insn.loc.col, SDL_GetError());

          SDL_DestroyPalette(pal);
        }

        awsm_debugf("cpu: birthed sdl3 with %s color palette",
                    x ? "custom" : "default");

        break;
      case AWSM_INSN_REND:
        if (!cpu->window)
          awsm_fatalf(
              "cpu[%s:%zu:%zu]: tried to render graphics but didn't initialize",
              insn.loc.file, insn.loc.line, insn.loc.col);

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
          awsm_fatalf("cpu[%s:%zu:%zu]: failed to update sdl3 texture:\n\t\t%s",
                      insn.loc.file, insn.loc.line, insn.loc.col,
                      SDL_GetError());
        if (!SDL_RenderClear(cpu->rend))
          awsm_fatalf("cpu[%s:%zu:%zu]: failed to clear sdl3 renderer:\n\t\t%s",
                      insn.loc.file, insn.loc.line, insn.loc.col,
                      SDL_GetError());
        if (!SDL_RenderTexture(cpu->rend, cpu->text, NULL, NULL))
          awsm_fatalf("cpu[%s:%zu:%zu]: failed to render sdl3 texture:\n\t\t%s",
                      insn.loc.file, insn.loc.line, insn.loc.col,
                      SDL_GetError());
        if (!SDL_RenderPresent(cpu->rend))
          awsm_fatalf(
              "cpu[%s:%zu:%zu]: failed to present sdl3 renderer:\n\t\t%s",
              insn.loc.file, insn.loc.line, insn.loc.col, SDL_GetError());

        static uint64_t last_tick = 0;
        uint64_t now = SDL_GetTicks();
        uint64_t elapsed = now - last_tick;

        if (last_tick != 0 && elapsed < 16)
          SDL_Delay(16 - elapsed);
        last_tick = SDL_GetTicks();

        break;
#endif
#ifndef AWSM_SDL
      case AWSM_INSN_INIX:
      case AWSM_INSN_INIT:
      case AWSM_INSN_REND:
        awsm_fatalf("cpu[%s:%zu:%zu]: this build of awsm does not support sdl3 "
                    "graphics",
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
#ifdef AWSM_SDL
  if (cpu->window) {
    SDL_DestroyTexture(cpu->text);
    SDL_DestroyRenderer(cpu->rend);
    SDL_DestroyWindow(cpu->window);
    SDL_Quit();
    awsm_debug("cpu: killed sdl3");
  }
#endif

  awsm_infof("cpu: died with exit code %d", cpu->status);
  return;
}
