#ifndef AWSM_CPU_H
#define AWSM_CPU_H

#ifdef AWSM_SDL
  #include <SDL3/SDL.h>
#endif

#include <stdbool.h>

#include "arg.h"
#include "ast.h"
#include "util.h"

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
  AWSM_CPU_SHF = 1 << 5,
  AWSM_CPU_TAB = 1 << 6,
  AWSM_CPU_BAK = 1 << 7,
} awsm_cpu_action;

typedef struct awsm_cpu {
  awsm_cpu_syms syms;
  awsm_args args;
  awsm_ast ast;

  uint8_t ram[32768 + 256 * 128];
  uint16_t reg[16];

  Arena * arena;
  int status;

#ifdef AWSM_SDL
  SDL_Window * window;
  SDL_Renderer * rend;
  SDL_Texture * text;
#endif
} awsm_cpu;

void awsm_cpu_lnk(awsm_cpu * cpu);

void awsm_cpu_run(awsm_cpu * cpu);

#endif
