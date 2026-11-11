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
  puts("      enable entering a debug console at BRK points");
  puts("  -s --stream <path>");
  puts("      make a stream available to the program");
  puts("  -e --entry <ident>");
  puts("      specify the entry function's identifier");
  puts("      this option defaults to, main");
}

awsm_args awsm_args_parse(char ** argv) {
  char * prog = argv[0];
  if (!prog)
    awsm_fatal("encountered invalid argument vector");

  argv++;
  char * arg = NULL;
  char * nxt = NULL;

  awsm_args args = {.entry = awsm_hash("main")};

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
    } else if (!strcmp(arg, "-s") || !strcmp(arg, "--stream")) {
      if (!nxt)
        awsm_fatal("expected file path after -s --stream");
      awsm_stream stream = {.id = awsm_hash(nxt), .fd = open(nxt, O_RDWR)};
      if (stream.fd < 0)
        awsm_fatalf("could not open stream file\n\t%s\n\t%s", nxt,
                    strerror(errno));
      for (ptrdiff_t i = 0; i < arrlen(args.streams); ++i) {
        if (args.streams[i].id == stream.id)
          awsm_fatalf("the hash of\n\t%s\ncollides with an existing hash", nxt);
      }
      arrput(args.streams, stream);
      argv++;
    } else if (!strcmp(arg, "-e") || !strcmp(arg, "--entry")) {
      if (!nxt)
        awsm_fatal("expected label string after -e --entry");
      args.entry = awsm_hash(nxt);
      argv++;
    } else {
      int tmp = open(arg, O_RDWR);
      if (tmp < 0)
        awsm_fatalf("could not open input file:\n\t%s\n\t%s", arg,
                    strerror(errno));
      arrput(args.inputs, tmp);
    }
  }

  return args;
}
