#include "args.h"

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>

#include "stb_ds.h"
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

awsm_args awsm_args_parse(char ** argv) {
  char * prog = argv[0];
  if (!prog)
    awsm_fatal("args: encountered invalid argument vector");

  argv++;
  char * arg = NULL;
  char * nxt = NULL;

  awsm_args args = {0};
  arrput(args.files, ((awsm_file){.id = "/dev/stdin", .fp = stdin}));
  arrput(args.files, ((awsm_file){.id = "/dev/stdout", .fp = stdout}));
  arrput(args.files, ((awsm_file){.id = "/dev/stderr", .fp = stderr}));

  while ((arg = *argv++) != NULL) {
    nxt = *argv;
    if (!strcmp(arg, "-V") || !strcmp(arg, "--version")) {
      awsm_args_version();
      exit(EXIT_SUCCESS);
    } else if (!strcmp(arg, "-H") || !strcmp(arg, "--help")) {
      awsm_args_help(prog);
      exit(EXIT_SUCCESS);
    } else if (!strcmp(arg, "-d") || !strcmp(arg, "--debug")) {
      args.debug = !args.debug;
    } else if (!strcmp(arg, "-f") || !strcmp(arg, "--file")) {
      if (!nxt)
        awsm_fatal("args: expected file path after -f --file");
      awsm_file file = {.id = nxt, .fp = fopen(nxt, "r+")};
      if (!file.fp)
        awsm_fatalf("args: could not open file:\n\t%s\n\t%s", nxt,
                    strerror(errno));
      for (ptrdiff_t i = 0; i < arrlen(args.files); i++)
        if (!strcmp(args.files[i].id, file.id))
          awsm_fatalf("file\n\t%s\n\tis already open", file.id);
      arrput(args.files, file);
      argv++;
    } else {
      awsm_file file = {.id = arg, .fp = fopen(arg, "r+")};
      if (!file.fp)
        awsm_fatalf("args: could not open input file:\n\t%s\n\t%s", file.id,
                    strerror(errno));
      for (ptrdiff_t i = 0; i < arrlen(args.inputs); i++)
        if (!strcmp(args.inputs[i].id, file.id))
          awsm_fatalf("input file\n\t%s\n\tis already open", file.id);
      arrput(args.inputs, file);
    }
  }

  return args;
}
