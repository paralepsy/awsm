#include <stddef.h>
#include <stdio.h>
#include <unistd.h>

#include "args.h"
#include "stb_ds.h"

int main(int _, char ** argv) {
  awsm_args args = awsm_args_parse(argv);

  puts("awsm_args {");
  printf("  inputs  = %s,\n", args.inputs ? "[...]" : "[]");
  printf("  streams = %s,\n", args.streams ? "[...]" : "[]");
  printf("  entry   = %u,\n", args.entry);
  printf("  debug   = %s,\n", args.debug ? "true" : "false");
  puts("}");

  return 0;
}
