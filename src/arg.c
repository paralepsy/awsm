#include "arg.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#include "clog.h"
#include "util.h"

void awsm_args_version(void) { puts("awsm " AWSM_VERSION); }

void awsm_args_help(char * prog) {
  awsm_args_version();
  puts("AWeSoMe and extremely small fantasy console with minimalist graphics");

  printf("\n%s [flags] <inputs>\n", prog);
  puts("  -v --version");
  puts("      print the version and exit");
  puts("  -h --help");
  puts("      print this message and exit");
  puts("  -f --file <path>");
  puts("      make a file available to the program");
  puts("  -l --logging <none|debug|info|warn|error>");
  puts("      specify the verbosity of logging, defaults to warn");
}

awsm_args awsm_args_parse(char ** argv, Arena * arena) {
  awsm_info("arg: came into existence");

  char * prog = argv[0];
  if (!prog)
    awsm_fatal("arg: encountered invalid argument vector");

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
    } else if (!strcmp(arg, "-f") || !strcmp(arg, "--file")) {
      if (!nxt)
        awsm_fatal("arg: expected file path after -f --file");
      awsm_file file = {.id = nxt, .fp = fopen(nxt, "r+")};
      if (!file.fp)
        awsm_fatalf("arg: could not open file:\n\t\t%s\n\t%s", nxt,
                    strerror(errno));
      for (size_t i = 0; i < args.files.count; i++)
        if (!strcmp(args.files.items[i].id, file.id))
          awsm_fatalf("arg: file is already open\n\t\t%s", file.id);
      arena_da_append(arena, &args.files, file);
      argv++;
    } else if (!strcmp(arg, "-l") || !strcmp(arg, "--logging")) {
      if (!nxt)
        awsm_fatal(
            "arg: expected string representing level after -l --logging");

      int oldprio = priority;

      if (!strcmp(nxt, "none"))
        priority = CLOG_PRIORITY_NONE;
      else if (!strcmp(nxt, "debug"))
        priority = CLOG_PRIORITY_DEBUG;
      else if (!strcmp(nxt, "info"))
        priority = CLOG_PRIORITY_INFO;
      else if (!strcmp(nxt, "warn"))
        priority = CLOG_PRIORITY_WARN;
      else if (!strcmp(nxt, "error"))
        priority = CLOG_PRIORITY_ERROR;
      else
        awsm_fatalf(
            "arg: expected level string after -l --logging, got:\n\t\t%s", nxt);

      if (oldprio < CLOG_PRIORITY_INFO)
        awsm_info("arg: came into existence");

      argv++;
    } else {
      awsm_file file = {.id = arg, .fp = fopen(arg, "r+")};
      if (!file.fp)
        awsm_fatalf("arg: could not open input file:\n\t\t%s\n\t%s", file.id,
                    strerror(errno));
      for (size_t i = 0; i < args.inputs.count; i++)
        if (!strcmp(args.inputs.items[i].id, file.id))
          awsm_fatalf("arg: input file is already open:\n\t\t%s", file.id);
      arena_da_append(arena, &args.inputs, file);
    }
  }

  if (!args.inputs.items)
    awsm_fatal("arg: no input files were provided");

  awsm_infof("arg: died after parsing %u files and %u inputs\n",
             args.files.count, args.inputs.count);
  return args;
}
