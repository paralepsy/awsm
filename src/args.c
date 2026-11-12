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
  puts("  -h --help");
  puts("      print this message and exit");
  puts("  -d --debug");
  puts("      enable entering a debug console at BRK points");
  puts("  -f --file <path>");
  puts("      make a file available to the program");
  puts("  -e --entry <ident>");
  puts("      specify the entry function's identifier");
  puts("      this option defaults to main");
  puts("  -s --sram <bytes>");
  puts("      specify how many bytes of system memory to provide");
  puts("      this option defaults to 32768");
  puts("  -v --vram <bytes>");
  puts("      specify how many bytes of video memory to provide");
  puts("      this option defaults to 32768");
}

awsm_args awsm_args_parse(char ** argv) {
  char * prog = argv[0];
  if (!prog)
    awsm_fatal("args: encountered invalid argument vector");

  argv++;
  char * arg = NULL;
  char * nxt = NULL;

  awsm_args args = {.entry = "main", .sram = 32768, .vram = 32768};
  arrput(args.files, ((awsm_file){.id = "/dev/stdin", .fp = stdin}));
  arrput(args.files, ((awsm_file){.id = "/dev/stdout", .fp = stdout}));
  arrput(args.files, ((awsm_file){.id = "/dev/stderr", .fp = stderr}));

  while ((arg = *argv++) != NULL) {
    nxt = *argv;
    if (!strcmp(arg, "-V") || !strcmp(arg, "--version")) {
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

      if (sram > UINT16_MAX - args.vram)
        awsm_fatalf(
            "args: sum of sram and vram (%u) exceeds the limit of 65535",
            sram + args.vram);
      args.sram = sram;
      argv++;
    } else if (!strcmp(arg, "-v") || !strcmp(arg, "--vram")) {
      if (!nxt)
        awsm_fatal("args: expected unsigned 16-bit integer after -v --vram");

      char * ep = NULL;
      size_t vram = strtoul(nxt, &ep, 0);
      if (*nxt == *ep || *ep != '\0')
        awsm_fatalf("args: expected unsigned 16-bit integer, got:\n\t%s", nxt);

      if (vram > UINT16_MAX - args.sram)
        awsm_fatalf(
            "args: sum of sram and vram (%u) exceeds the limit of 65535",
            args.sram + vram);
      args.vram = vram;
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
