#include "tok.h"

#include <ctype.h>
#include <stdbool.h>
#include <string.h>

#include "cpu.h"
#include "insn.h"
#include "util.h"

static awsm_tok_location awsm_prevloc;
static chars awsm_captbuf;

static int awsm_tok_next(FILE * fp, awsm_tok_location * loc,
                         Arena * capt_arena) {
  awsm_prevloc = *loc;
  int ch = fgetc(fp);
  if (ch == '\n') {
    loc->line++;
    loc->col = 1;
  } else if (ch != EOF) {
    loc->col++;
    arena_da_append(capt_arena, &awsm_captbuf, (char)ch);
  }
  return ch;
}

static void awsm_tok_back(FILE * fp, int ch, awsm_tok_location * loc) {
  if (ch != EOF) {
    ungetc(ch, fp);
    awsm_captbuf.count--;
    *loc = awsm_prevloc;
  }
}

chars awsm_tok_string(FILE * fp, awsm_tok_location * loc, Arena * str_arena,
                      Arena * capt_arena) {
  int ch = EOF;
  chars str = {0};
  bool in_escape = false;

  while ((ch = awsm_tok_next(fp, loc, capt_arena))) {
    if (ch == EOF) {
      awsm_fatalf("tok[%s:%zu:%zu]: file ended before closing \" was found\n",
                  loc->file, loc->line, loc->col);
    }

    if (!in_escape && ch == '"') {
      break;
    }

    if (in_escape) {
      in_escape = false;
      switch (ch) {
      case '\\':
        arena_da_append(str_arena, &str, '\\');
        continue;
      case '\'':
        arena_da_append(str_arena, &str, '\'');
        continue;
      case '"':
        arena_da_append(str_arena, &str, '\"');
        continue;
      case '?':
        arena_da_append(str_arena, &str, '\?');
        continue;
      case '0':
        arena_da_append(str_arena, &str, '\0');
        continue;
      case 'n':
        arena_da_append(str_arena, &str, '\n');
        continue;
      case 't':
        arena_da_append(str_arena, &str, '\t');
        continue;
      case 'a':
        arena_da_append(str_arena, &str, '\a');
        continue;
      case 'b':
        arena_da_append(str_arena, &str, '\b');
        continue;
      case 'f':
        arena_da_append(str_arena, &str, '\f');
        continue;
      case 'r':
        arena_da_append(str_arena, &str, '\r');
        continue;
      case 'v':
        arena_da_append(str_arena, &str, '\v');
        continue;
      default:
        awsm_fatalf(
            "tok[%s:%zu:%zu]: encountered invalid escape sequence\n\t\t\\%c",
            loc->file, loc->line, loc->col, ch);
      }
    }

    if (ch == '\\')
      in_escape = true;
    else
      arena_da_append(str_arena, &str, (char)ch);
  }

  return str;
}

void awsm_tok_ify(awsm_args args, size_t idx, awsm_toks * toks,
                  Arena * tok_arena, Arena * str_arena, Arena * tmp_arena) {
  awsm_info("tok: came into existence");

  int ch = EOF;
  awsm_file file = args.inputs.items[idx];
  awsm_tok_location loc = {file.id, 1, 1};

  while ((ch = awsm_tok_next(file.fp, &loc, str_arena)) != EOF) {
    awsm_tok tok = {0};
    awsm_tok_location sloc = loc;
    sloc.col--;

    switch (ch) {
    case '#':
      while ((ch = awsm_tok_next(file.fp, &loc, tmp_arena)) != EOF &&
             ch != '\n')
        ;
      awsm_captbuf.count = 0;
      continue;
    case '@':
      if ((ch = awsm_tok_next(file.fp, &loc, str_arena)) != EOF && ch != '"')
        awsm_fatalf("tok[%s:%zu:%zu]: encountered unexpected token:\n\t\t%c",
                    loc.file, loc.line, loc.col, ch);

      tok.type = AWSM_TOK_NUMBER;
      chars str = awsm_tok_string(file.fp, &loc, tmp_arena, str_arena);
      for (size_t j = 0; j < args.files.count; j++) {
        size_t id_len = strlen(args.files.items[j].id);
        if (id_len == str.count &&
            !memcmp(args.files.items[j].id, str.items, id_len)) {
          tok.data.num = j;
          goto found;
        }
      }
      awsm_fatalf("tok[%s:%zu:%zu]: could not find referenced file:\n\t\t%.*s",
                  loc.file, loc.line, loc.col, (int)str.count, str.items);
    found:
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
      tok.data.str = awsm_tok_string(file.fp, &loc, str_arena, str_arena);
      break;
    default:
      if (isspace(ch)) {
        awsm_captbuf.count = 0;
        continue;
      }

      if (isalpha(ch) || ch == '_') {
        chars str = {0};
        arena_da_append(tmp_arena, &str, (char)ch);

        while ((ch = awsm_tok_next(file.fp, &loc, str_arena)) != EOF &&
               (isalnum(ch) || ch == '_'))
          arena_da_append(tmp_arena, &str, (char)ch);

        arena_da_append(tmp_arena, &str, '\0');
        awsm_tok_back(file.fp, ch, &loc);

        if (str.count == sizeof("code") &&
            !memcmp(str.items, "code", sizeof("code"))) {
          tok.type = AWSM_TOK_CODE;
        } else if (str.count == sizeof("data") &&
                   !memcmp(str.items, "data", sizeof("data"))) {
          tok.type = AWSM_TOK_DATA;
        } else if (str.count == sizeof("r0") &&
                   !memcmp(str.items, "r0", sizeof("r0"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R0;
        } else if (str.count == sizeof("r1") &&
                   !memcmp(str.items, "r1", sizeof("r1"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R1;
        } else if (str.count == sizeof("r2") &&
                   !memcmp(str.items, "r2", sizeof("r2"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R2;
        } else if (str.count == sizeof("r3") &&
                   !memcmp(str.items, "r3", sizeof("r3"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R3;
        } else if (str.count == sizeof("r4") &&
                   !memcmp(str.items, "r4", sizeof("r4"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R4;
        } else if (str.count == sizeof("r5") &&
                   !memcmp(str.items, "r5", sizeof("r5"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R5;
        } else if (str.count == sizeof("r6") &&
                   !memcmp(str.items, "r6", sizeof("r6"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R6;
        } else if (str.count == sizeof("r7") &&
                   !memcmp(str.items, "r7", sizeof("r7"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R7;
        } else if (str.count == sizeof("r8") &&
                   !memcmp(str.items, "r8", sizeof("r8"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R8;
        } else if (str.count == sizeof("r9") &&
                   !memcmp(str.items, "r9", sizeof("r9"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_R9;
        } else if (str.count == sizeof("v0") &&
                   !memcmp(str.items, "v0", sizeof("v0"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_V0;
        } else if (str.count == sizeof("v1") &&
                   !memcmp(str.items, "v1", sizeof("v1"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_V1;
        } else if (str.count == sizeof("v2") &&
                   !memcmp(str.items, "v2", sizeof("v2"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_V2;
        } else if (str.count == sizeof("bp") &&
                   !memcmp(str.items, "bp", sizeof("bp"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_BP;
        } else if (str.count == sizeof("ip") &&
                   !memcmp(str.items, "ip", sizeof("ip"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_IP;
        } else if (str.count == sizeof("sp") &&
                   !memcmp(str.items, "sp", sizeof("sp"))) {
          tok.type = AWSM_TOK_REG;
          tok.data.reg = AWSM_INSN_SP;
        } else if (str.count == sizeof("lod") &&
                   !memcmp(str.items, "lod", sizeof("lod"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_LOD;
        } else if (str.count == sizeof("str") &&
                   !memcmp(str.items, "str", sizeof("str"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_STR;
        } else if (str.count == sizeof("add") &&
                   !memcmp(str.items, "add", sizeof("add"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_ADD;
        } else if (str.count == sizeof("sub") &&
                   !memcmp(str.items, "sub", sizeof("sub"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_SUB;
        } else if (str.count == sizeof("mul") &&
                   !memcmp(str.items, "mul", sizeof("mul"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_MUL;
        } else if (str.count == sizeof("div") &&
                   !memcmp(str.items, "div", sizeof("div"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_DIV;
        } else if (str.count == sizeof("shf") &&
                   !memcmp(str.items, "shf", sizeof("shf"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_SHF;
        } else if (str.count == sizeof("and") &&
                   !memcmp(str.items, "and", sizeof("and"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_AND;
        } else if (str.count == sizeof("orr") &&
                   !memcmp(str.items, "orr", sizeof("orr"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_ORR;
        } else if (str.count == sizeof("xor") &&
                   !memcmp(str.items, "xor", sizeof("xor"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_XOR;
        } else if (str.count == sizeof("eqq") &&
                   !memcmp(str.items, "eqq", sizeof("eqq"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_EQQ;
        } else if (str.count == sizeof("ltu") &&
                   !memcmp(str.items, "ltu", sizeof("ltu"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_LTU;
        } else if (str.count == sizeof("lts") &&
                   !memcmp(str.items, "lts", sizeof("lts"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_LTS;
        } else if (str.count == sizeof("jiz") &&
                   !memcmp(str.items, "jiz", sizeof("jiz"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_JIZ;
        } else if (str.count == sizeof("jnz") &&
                   !memcmp(str.items, "jnz", sizeof("jnz"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_JNZ;
        } else if (str.count == sizeof("int") &&
                   !memcmp(str.items, "int", sizeof("int"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_INT;
        } else if (str.count == sizeof("mov") &&
                   !memcmp(str.items, "mov", sizeof("mov"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_MOV;
        } else if (str.count == sizeof("cll") &&
                   !memcmp(str.items, "cll", sizeof("cll"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_CLL;
        } else if (str.count == sizeof("ret") &&
                   !memcmp(str.items, "ret", sizeof("ret"))) {
          tok.type = AWSM_TOK_INSN;
          tok.data.insn = AWSM_INSN_RET;
        } else if (str.count == sizeof("exit") &&
                   !memcmp(str.items, "exit", sizeof("exit"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_INSN_EXIT;
        } else if (str.count == sizeof("zget") &&
                   !memcmp(str.items, "zget", sizeof("zget"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_INSN_ZGET;
        } else if (str.count == sizeof("zput") &&
                   !memcmp(str.items, "zput", sizeof("zput"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_INSN_ZPUT;
        } else if (str.count == sizeof("xget") &&
                   !memcmp(str.items, "xget", sizeof("xget"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_INSN_XGET;
        } else if (str.count == sizeof("xput") &&
                   !memcmp(str.items, "xput", sizeof("xput"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_INSN_XPUT;
        } else if (str.count == sizeof("init") &&
                   !memcmp(str.items, "init", sizeof("init"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_INSN_INIT;
        } else if (str.count == sizeof("inix") &&
                   !memcmp(str.items, "inix", sizeof("inix"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_INSN_INIX;
        } else if (str.count == sizeof("rend") &&
                   !memcmp(str.items, "rend", sizeof("rend"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_INSN_REND;
        } else if (str.count == sizeof("dbug") &&
                   !memcmp(str.items, "dbug", sizeof("dbug"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_INSN_DBUG;
        } else if (str.count == sizeof("w") &&
                   !memcmp(str.items, "w", sizeof("w"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_CPU_W;
        } else if (str.count == sizeof("a") &&
                   !memcmp(str.items, "a", sizeof("a"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_CPU_A;
        } else if (str.count == sizeof("s") &&
                   !memcmp(str.items, "s", sizeof("s"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_CPU_S;
        } else if (str.count == sizeof("d") &&
                   !memcmp(str.items, "d", sizeof("d"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_CPU_D;
        } else if (str.count == sizeof("ent") &&
                   !memcmp(str.items, "ent", sizeof("ent"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_CPU_ENT;
        } else if (str.count == sizeof("shf") &&
                   !memcmp(str.items, "shf", sizeof("shf"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_CPU_SHF;
        } else if (str.count == sizeof("tab") &&
                   !memcmp(str.items, "tab", sizeof("tab"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_CPU_TAB;
        } else if (str.count == sizeof("bak") &&
                   !memcmp(str.items, "bak", sizeof("bak"))) {
          tok.type = AWSM_TOK_NUMBER;
          tok.data.num = AWSM_CPU_BAK;
        } else
          tok.type = AWSM_TOK_IDENT;

        if (tok.type == AWSM_TOK_IDENT) {
          tok.data.str = (chars){
              .items = arena_memdup(str_arena, str.items,
                                    str.count * sizeof(*str.items)),
              .count = str.count,
              .capacity = str.count,
          };
          break;
        }

        break;
      } else if (ch == '-' || isdigit(ch)) {
        bool neg = ch == '-';
        if (neg && !isdigit((ch = awsm_tok_next(file.fp, &loc, str_arena))))
          awsm_fatalf(
              "tok[%s:%zu:%zu]: expected digit after '-', got:\n\t\t%.*s",
              loc.file, loc.line, loc.col, ch == EOF ? 3 : 1,
              ch == EOF ? "EOF" : (char[]){ch});

        tok.data.num = ch - '0';
        while ((ch = awsm_tok_next(file.fp, &loc, str_arena)) != EOF) {
          if (isdigit(ch))
            tok.data.num = (tok.data.num * 10) + (ch - '0');
          else {
            awsm_tok_back(file.fp, ch, &loc);
            break;
          }
        }

        if (neg)
          tok.data.num = -tok.data.num;
        tok.type = AWSM_TOK_NUMBER;
        break;
      }
      awsm_fatalf("tok[%s:%zu:%zu]: encountered unexpected token:\n\t\t%c",
                  loc.file, loc.line, loc.col, ch);
    }
    arena_da_append(str_arena, &awsm_captbuf, '\0');
    tok.loc = sloc;
    tok.capt = awsm_captbuf.items;
    awsm_captbuf = (chars){0};
    arena_da_append(tok_arena, toks, tok);
  }

  awsm_infof("tok: died after parsing %u tokens\n", toks->count);
}
