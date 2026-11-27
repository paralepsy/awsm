# awsm

AWeSoMe and extremely small fantasy assembly dialect, complete with graphics

## architecture
an awsm program gets 64 kib of ram. 32 kib is for sram (data + stack + etc) and the other 32 kib is for vram (256x128 screen). all data blocks are linked into sram starting at 0 before runtime. also the stack grows upwards. each byte in vram is an index into the palette, which is either the default rgb332 or a custom palette set by the user. for syntax and semantics examples see the `examples` directory in `main`.

## quick start
```sh
./build b && ./awsm examples/hello.awsm
```

## build
i unfortunately have a irrational hatred of build systems, so awsm uses a custom pure `sh` build script. also, building requires `git` and a C99 compiler capable of GNU extensions (like `gcc` or `clang`).

the following environment variables are available:
| name     | does                                                           |
|----------|----------------------------------------------------------------|
| `NOVID`  | set to anything to disable graphics support                    |
| `DEBUG`  | set to anything to enable ASan, UBSan, and debug symbols       |
| `SMALL`  | set to anything to enable small binary optimizations           |
| `VFAST`  | set to anything to enable heavy optimizations                  |
| `CC`     | override C compiler; defaults to `clang`                       |
| `CFLAGS` | add extra flags besides the core set (see the script for more) |
| `FC`     | override C formatter; defaults to `clang-format`               |
| `FFLAGS` | override formatter flags; defaults to `-i`                     |
| `TARGET` | specify the name of the resulting binary                       |
| `PREFIX` | specify where to install the binary                            |

the following commands are available:
| name              | does                                       |
|-------------------|--------------------------------------------|
| `b, build`        | install dependencies and build the project |
| `c, clean`        | clean build artefacts                      |
| `i, install`      | install `TARGET` into `PREFIX`             |
| `l, install_link` | symlink `TARGET` into `PREFIX`             |
| `u, uninstall`    | remove `TARGET` from `PREFIX`              |
| `g, genflags`     | generate a `compile_flags.txt`             |
| `f, format`       | format all `.c` and `.h` files             |

## registers

*NOTE*: "volatile" registers may be used as general purpose if certain functionality is unused.

| name | does                                                                 |
|------|----------------------------------------------------------------------|
| `r0` | arg 1                                                                |
| `r1` | arg 2                                                                |
| `r2` | arg 3                                                                |
| `r3` | arg 4                                                                |
| `r4` | ret 1                                                                |
| `r5` | ret 2                                                                |
| `r6` | caller 1                                                             |
| `r7` | caller 2                                                             |
| `r8` | callee 1                                                             |
| `r9` | callee 2                                                             |
| `v0` | volatile 1 (clobbered by `cll`/`ret`)                                |
| `v1` | volatile 2 (clobbered by `cll`/`ret`)                                |
| `v2` | volatile 3 (used to store a bitmask of keypresses if graphics is on) |
| `bp` | block pointer                                                        |
| `ip` | instruction pointer                                                  |
| `sp` | stack pointer                                                        |

## instructions

*NOTE*: "pseudo" instructions are basically syntactic sugar for other ops.
also, `any = reg | label | imm`

| name  | operands                 | does                                                                                |
|-------|--------------------------|-------------------------------------------------------------------------------------|
| `lod` | `reg, any0, any1`        | `reg = ram[any0 + any1]`                                                            |
| `str` | `any0, any1, any2`       | `ram[any1 + any2] = any0`                                                           |
| `add` | `reg, any0, any1`        | `reg = any0 + any1`                                                                 |
| `sub` | `reg, any0, any1`        | `reg = any0 - any1`                                                                 |
| `mul` | `reg, any0, any1`        | `reg = any0 * any1`                                                                 |
| `div` | `reg0, reg1, any0, any1` | `(reg0 = any0 / any1, reg1 = any0 % any1)`                                          |
| `shf` | `reg, any0, any1`        | `reg = (any1 ≤ -16 \|\| any1 ≥ 16) ? 0 : (any1 < 0 ? any0 << -any1 : any0 >> any1)` |
| `and` | `reg, any0, any1`        | `reg = any0 & any1`                                                                 |
| `orr` | `reg, any0, any1`        | `reg = any0 \| any1`                                                                |
| `xor` | `reg, any0, any1`        | `reg = any0 ^ any1`                                                                 |
| `eqq` | `reg, any0, any1`        | `reg = any0 == any1`                                                                |
| `ltu` | `reg, any0, any1`        | `reg = any0 < any1`                                                                 |
| `lts` | `reg, any0, any1`        | `reg = (int16_t)any0 < (int16_t)any1`                                               |
| `jiz` | `any0, any1, any2`       | `any0 ? 0 : (bp = any1, ip = any2)`                                                 |
| `jnz` | `any0, any1, any2`       | `any0 ? (bp = any1, ip = any2) : 0`                                                 |
| `int` | `any`                    | see heading "interrupts"                                                            |
| `mov` | `reg, any`               | `reg = any` (pseudo)                                                                |
| `cll` | `any`                    | `(ram[sp] = bp, ram[sp + 1] = ip + 1, sp += 2, bp = any, ip = 0)` (pseudo)          |
| `ret` |                          | `(sp -= 2, bp = ram[sp], ip = ram[sp + 1])` (pseudo)                                |

## interrupts

| name   | operands     | does                                                                                                          |
|--------|--------------|---------------------------------------------------------------------------------------------------------------|
| `exit` | `r0`         | exit with code `r0`                                                                                           |
| `xget` | `r0, r1, r2` | read a line of maximum `r2` bytes into address `r1` from stream `r0`, and write the characters read into `r4` |
| `zget` | `r0, r1, r2` | `xget`, but null terminated, and doesn't write to `r4`                                                        |
| `xput` | `r0, r1, r2` | print `r2` characters from address `r1` to stream `r0`, and write the characters printed into `r4`            |
| `zput` | `r0, r1`     | `xput`, but null terminated and doesn't write to `r4`                                                         |
| `inix` | `r0`         | initialize graphics, reading 256 rgb332 bytes starting from address `r0` to set palette                       |
| `init` |              | `inix`, but use default colors                                                                                |
| `rend` |              | render the screen, provided graphics is initialized                                                           |
| `dbug` |              | commence a dump of all registers                                                                              |
