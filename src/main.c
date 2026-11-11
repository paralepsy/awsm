#include <stddef.h>
#include <stdio.h>
#include <unistd.h>

#include "args.h"
#include "stb_ds.h"

int main(int _, char ** argv) {
  awsm_args args = awsm_args_parse(argv);

  puts("awsm_args {");
  printf("  debug  = %s,\n", args.debug ? "true" : "false");
  printf("  inputs = %s,\n", args.inputs ? "[...]" : "[]");
  printf("  files  = %s,\n", args.files ? "[...]" : "[]");
  printf("  entry  = %u,\n", args.entry);
  printf("  sram   = %u,\n", args.sram);
  printf("  vram   = %u,\n", args.vram);
  puts("}");

  return 0;
}
