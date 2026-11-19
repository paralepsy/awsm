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
                  .reg[AWSM_INSN_SP] = INT16_MAX};
  awsm_cpu_lnk(&cpu);
  awsm_cpu_run(&cpu);

#ifdef AWSM_DEBUG
  arena_free(&immortal);
#endif

  return cpu.status;
}
