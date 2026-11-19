#include "args.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "util.h"

void awsm_args_version(void) { puts("awsm " AWSM_VERSION); }

void awsm_args_help(char * prog) {
  awsm_args_version();
  puts("AWeSoMe fantasy assembly dialect, complete with graphics via sdl");

  printf("\n%s [flags] <inputs>\n", prog);
  puts("  -v --version");
  puts("      print the version and exit");
  puts("  -h --help");
  puts("      print this message and exit");
  puts("  -d --debug");
  puts("      enable entering a debug console at breakpoints");
  puts("  -f --file <path>");
  puts("      make a file available to the program");
}

awsm_args awsm_args_parse(char ** argv, Arena * arena) {
  char * prog = argv[0];
  if (!prog)
    awsm_fatal("args: encountered invalid argument vector");

  argv++;
  char * arg = NULL;
  char * nxt = NULL;

  awsm_args args = {0};
  arena_da_append(arena, &args.files,
                  ((awsm_file){.id = "/dev/stdin", .fp = stdin}));
  arena_da_append(arena, &args.files,
                  ((awsm_file){.id = "/dev/stdout", .fp = stdout}));
  arena_da_append(arena, &args.files,
                  ((awsm_file){.id = "/dev/stderr", .fp = stderr}));

  while ((arg = *argv++) != NULL) {
    nxt = *argv;
    if (!strcmp(arg, "-v") || !strcmp(arg, "--version")) {
      awsm_args_version();
      exit(EXIT_SUCCESS);
    } else if (!strcmp(arg, "-h") || !strcmp(arg, "--help")) {
      awsm_args_help(prog);
      exit(EXIT_SUCCESS);
    } else if (!strcmp(arg, "-d") || !strcmp(arg, "--debug")) {
      args.debug = !args.debug;
    } else if (!strcmp(arg, "-f") || !strcmp(arg, "--file")) {
      if (!nxt)
        awsm_fatal("args: expected file path after -f --file");
      awsm_file file = {.id = nxt, .fp = fopen(nxt, "r+")};
      if (!file.fp)
        awsm_fatalf("args: could not open file:\n\t\t%s\n\t%s", nxt,
                    strerror(errno));
      for (size_t i = 0; i < args.files.count; i++)
        if (!strcmp(args.files.items[i].id, file.id))
          awsm_fatalf("args: file is already open\n\t\t%s", file.id);
      arena_da_append(arena, &args.files, file);
      argv++;
    } else {
      awsm_file file = {.id = arg, .fp = fopen(arg, "r+")};
      if (!file.fp)
        awsm_fatalf("args: could not open input file:\n\t\t%s\n\t%s", file.id,
                    strerror(errno));
      for (size_t i = 0; i < args.inputs.count; i++)
        if (!strcmp(args.inputs.items[i].id, file.id))
          awsm_fatalf("args: input file is already open:\n\t\t%s", file.id);
      arena_da_append(arena, &args.inputs, file);
    }
  }

  if (!args.inputs.items)
    awsm_fatal("args: no input files were provided");

  return args;
}
