#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>

#include "arg.h"
#include "ast.h"
#include "cpu.h"
#include "tok.h"
#include "util.h"

uint8_t priority = CLOG_PRIORITY_WARN;

int main(int argc, char ** argv) {
  (void)argc;
  Arena immortal = {0}, mortal = {0}, demortal = {0};

  awsm_args args = awsm_args_parse(argv, &immortal);
  if (!args.inputs.items)
    return 0;

  awsm_toks toks = {0};
  for (size_t i = 0; i < args.inputs.count; i++) {
    awsm_tok_ify(args, i, &toks, &mortal, &immortal, &demortal);
    arena_free(&demortal);
  }

  awsm_ast ast = awsm_ast_ify(toks, &immortal);
  arena_free(&mortal);

  awsm_cpu cpu = {.ast = ast,
                  .args = args,
                  .arena = &immortal,
                  .status = 0,
#ifdef AWSM_VID
                  .vid = {.title = "AWSM Window (4x scaled 256x128 RGB332)",
                          .width = AWSM_CPU_RWIDTH,
                          .height = AWSM_CPU_RHEIGHT}
#endif
  };
  awsm_cpu_lnk(&cpu);
  awsm_cpu_run(&cpu);

#ifdef AWSM_DEBUG
  arena_free(&immortal);
#endif

  return cpu.status;
}
