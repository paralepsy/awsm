#include "tok.h"

#include <ctype.h>
#include <stdbool.h>
#include <string.h>

#include "util.h"

static awsm_tok_location awsm_prevloc;
static char * awsm_captbuf;

static int awsm_tok_next(FILE * fp, awsm_tok_location * loc) {
  awsm_prevloc = *loc;
  int ch = fgetc(fp);
  if (ch == '\n') {
    loc->line++;
    loc->col = 1;
  } else if (ch != EOF) {
    loc->col++;
    arrput(awsm_captbuf, ch);
  }
  return ch;
}

static void awsm_tok_back(FILE * fp, int ch, awsm_tok_location * loc) {
  if (ch != EOF) {
    ungetc(ch, fp);
    arrpop(awsm_captbuf);
    *loc = awsm_prevloc;
  }
}

char * awsm_tok_string(FILE * fp, awsm_tok_location * loc) {
  int ch = EOF;
  char * str = NULL;
  bool in_escape = false;

  while ((ch = awsm_tok_next(fp, loc))) {
    if (ch == EOF) {
      awsm_fatalf(
          "tok: file ended before closing \" was found (file %s, line %zu, "
          "col %zu)\n\t",
          loc->file, loc->line, loc->col);
    }

    if (!in_escape && ch == '"') {
      break;
    }

    if (in_escape) {
      in_escape = false;
      switch (ch) {
      case '\\':
        arrput(str, '\\');
        continue;
      case '\'':
        arrput(str, '\'');
        continue;
      case '"':
        arrput(str, '\"');
        continue;
      case '?':
        arrput(str, '\?');
        continue;
      case '0':
        arrput(str, '\0');
        continue;
      case 'n':
        arrput(str, '\n');
        continue;
      case 't':
        arrput(str, '\t');
        continue;
      case 'a':
        arrput(str, '\a');
        continue;
      case 'b':
        arrput(str, '\b');
        continue;
      case 'f':
        arrput(str, '\f');
        continue;
      case 'r':
        arrput(str, '\r');
        continue;
      case 'v':
        arrput(str, '\v');
        continue;
      default:
        awsm_fatalf(
            "tok: encountered invalid escape sequence (file %s, line %zu, col "
            "%zu)\n\t\\%c",
            loc->file, loc->line, loc->col, ch);
      }
    }

    if (ch == '\\')
      in_escape = true;
    else
      arrput(str, ch);
  }

  return str;
}

void awsm_tok_ify(awsm_args args, ptrdiff_t idx, awsm_tok ** toks) {
  int ch = EOF;
  awsm_file file = args.inputs[idx];
  awsm_tok_location loc = {file.id, 1, 1};

  while ((ch = awsm_tok_next(file.fp, &loc)) != EOF) {
    awsm_tok tok = {0};
    awsm_tok_location sloc = loc;
    sloc.col--;

    switch (ch) {
    case '#':
      if ((ch = awsm_tok_next(file.fp, &loc)) != EOF && ch != '"')
        awsm_fatalf("tok: encountered unexpected token (file %s, line %zu, col "
                    "%zu):\n\t%c",
                    loc.file, loc.line, loc.col, ch);

      tok.type = AWSM_TOK_NUMBER;
      char * str = awsm_tok_string(file.fp, &loc);
      arrput(str, '\0');
      for (ptrdiff_t j = 0; j < arrlen(args.files); j++) {
        if (!strcmp(args.files[j].id, str)) {
          tok.data.num = j;
          goto found;
        }
      }
      awsm_fatalf(
          "could not find referenced file: (file %s, line %zu, col %zu)\n\t%s",
          loc.file, loc.line, loc.col, str);
    found:
      arrfree(str);
      break;
    case '{':
      tok.type = AWSM_TOK_LBRACE;
      break;
    case '}':
      tok.type = AWSM_TOK_RBRACE;
      break;
    case '.':
      tok.type = AWSM_TOK_DOT;
      break;
    case '=':
      tok.type = AWSM_TOK_EQ;
      break;
    case ',':
      tok.type = AWSM_TOK_COMMA;
      break;
    case ';':
      tok.type = AWSM_TOK_SEMI;
      break;
    case '"':
      tok.type = AWSM_TOK_STRING;
      tok.data.str = awsm_tok_string(file.fp, &loc);
      break;
    default:
      if (isspace(ch)) {
        arrsetlen(awsm_captbuf, 0);
        continue;
      }

      if (isalpha(ch) || ch == '_') {
        char * str = NULL;
        arrput(str, ch);

        while ((ch = awsm_tok_next(file.fp, &loc)) != EOF &&
               (isalnum(ch) || ch == '_'))
          arrput(str, ch);

        arrput(str, '\0');
        awsm_tok_back(file.fp, ch, &loc);

        if (!strcmp(str, "code")) {
          tok.type = AWSM_TOK_CODE;
        } else if (!strcmp(str, "data")) {
          tok.type = AWSM_TOK_DATA;
        } else if (!strcmp(str, "r0")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R0;
        } else if (!strcmp(str, "r1")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R1;
        } else if (!strcmp(str, "r2")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R2;
        } else if (!strcmp(str, "r3")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R3;
        } else if (!strcmp(str, "r4")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R4;
        } else if (!strcmp(str, "r5")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R5;
        } else if (!strcmp(str, "r6")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R6;
        } else if (!strcmp(str, "r7")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R7;
        } else if (!strcmp(str, "r8")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R8;
        } else if (!strcmp(str, "r9")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R9;
        } else if (!strcmp(str, "r10")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R10;
        } else if (!strcmp(str, "r11")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R11;
        } else if (!strcmp(str, "r12")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R12;
        } else if (!strcmp(str, "r13")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R13;
        } else if (!strcmp(str, "r14")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R14;
        } else if (!strcmp(str, "r15")) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R15;
        } else if (!strcmp(str, "mov")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_MOV;
        } else if (!strcmp(str, "lod")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_LOD;
        } else if (!strcmp(str, "str")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_STR;
        } else if (!strcmp(str, "add")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_ADD;
        } else if (!strcmp(str, "sub")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_SUB;
        } else if (!strcmp(str, "mul")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_MUL;
        } else if (!strcmp(str, "div")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_DIV;
        } else if (!strcmp(str, "shf")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_SHF;
        } else if (!strcmp(str, "and")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_AND;
        } else if (!strcmp(str, "orr")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_ORR;
        } else if (!strcmp(str, "xor")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_XOR;
        } else if (!strcmp(str, "eqq")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_EQQ;
        } else if (!strcmp(str, "ltu")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_LTU;
        } else if (!strcmp(str, "lts")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_LTS;
        } else if (!strcmp(str, "jiz")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_JIZ;
        } else if (!strcmp(str, "jnz")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_JNZ;
        } else if (!strcmp(str, "psh")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_PSH;
        } else if (!strcmp(str, "pop")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_POP;
        } else if (!strcmp(str, "int")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_INT;
        } else if (!strcmp(str, "cll")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_CLL;
        } else if (!strcmp(str, "ret")) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_RET;
        } else {
          tok.type = AWSM_TOK_IDENT;
        }

        if (tok.type == AWSM_TOK_IDENT) {
          tok.data.str = str;
          break;
        }

        arrfree(str);
        break;
      }

      else if (isdigit(ch)) {
        tok.data.num = ch - '0';
        while ((ch = awsm_tok_next(file.fp, &loc)) != EOF) {
          if (isdigit(ch))
            tok.data.num = (tok.data.num * 10) + (ch - '0');
          else {
            awsm_tok_back(file.fp, ch, &loc);
            break;
          }
        }
        tok.type = AWSM_TOK_NUMBER;
        break;
      }

      awsm_fatalf("tok: encountered unexpected token (file %s, line %zu, col "
                  "%zu):\n\t%c",
                  loc.file, loc.line, loc.col, ch);
    }

    arrput(awsm_captbuf, '\0');
    tok.loc = sloc;
    tok.capt = awsm_captbuf;
    awsm_captbuf = NULL;
    arrput(*toks, tok);
  }

  arrfree(awsm_captbuf);
}
