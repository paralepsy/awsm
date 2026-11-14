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
  puts("  -V --version");
  puts("      print the version and exit");
  puts("  -H --help");
  puts("      print this message and exit");
  puts("  -d --debug");
  puts("      enable entering a debug console at breakpoints");
  puts("  -f --file <path>");
  puts("      make a file available to the program");
  puts("  -e --entry <ident>");
  puts("      specify the entry function's identifier");
  puts("      this option defaults to main");
  puts("  -s --sram <bytes>");
  puts("      specify how many bytes of system memory to provide");
  puts("      this option defaults to 32767");
  puts("  -w --width <num>");
  puts("      specify the width of the output screen");
  puts("      this option defaults to 256");
  puts("  -h --height <num>");
  puts("      specify the height of the output screen");
  puts("      this option defaults to 128");
}

awsm_args awsm_args_parse(char ** argv) {
  char * prog = argv[0];
  if (!prog)
    awsm_fatal("args: encountered invalid argument vector");

  argv++;
  char * arg = NULL;
  char * nxt = NULL;

  awsm_args args = {
      .entry = "main", .sram = 32767, .width = 256, .height = 128};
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
    } else if (!strcmp(arg, "-e") || !strcmp(arg, "--entry")) {
      if (!nxt)
        awsm_fatal("args: expected label string after -e --entry");
      args.entry = nxt;
      argv++;
    } else if (!strcmp(arg, "-s") || !strcmp(arg, "--sram")) {
      if (!nxt)
        awsm_fatal("args: expected unsigned 16-bit integer after -s --sram");

      char * ep = NULL;
      size_t sram = strtoul(nxt, &ep, 0);
      if (*nxt == *ep || *ep != '\0')
        awsm_fatalf("args: expected unsigned 16-bit integer after, got:\n\t%s",
                    nxt);

      if (args.width * args.height + sram > UINT16_MAX)
        awsm_fatalf(
            "args: sum of sram and vram (%u) exceeds the limit of 65535",
            sram + args.width * args.height);
      args.sram = sram;
      argv++;
    } else if (!strcmp(arg, "-w") || !strcmp(arg, "--width")) {
      if (!nxt)
        awsm_fatal("args: expected unsigned 16-bit integer after -w --width");

      char * ep = NULL;
      size_t width = strtoul(nxt, &ep, 0);
      if (*nxt == *ep || *ep != '\0')
        awsm_fatalf("args: expected unsigned 16-bit integer, got:\n\t%s", nxt);

      if (width * args.height + args.sram > UINT16_MAX)
        awsm_fatalf(
            "args: sum of sram and vram (%u) exceeds the limit of 65535",
            width * args.height + args.sram);
      args.width = width;
      argv++;
    } else if (!strcmp(arg, "-h") || !strcmp(arg, "--height")) {
      if (!nxt)
        awsm_fatal("args: expected unsigned 16-bit integer after -h --height");

      char * ep = NULL;
      size_t height = strtoul(nxt, &ep, 0);
      if (*nxt == *ep || *ep != '\0')
        awsm_fatalf("args: expected unsigned 16-bit integer, got:\n\t%s", nxt);

      if (args.width * height + args.sram > UINT16_MAX)
        awsm_fatalf(
            "args: sum of sram and vram (%u) exceeds the limit of 65535",
            args.width * height + args.sram);
      args.height = height;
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
