# awsm

AWeSoMe fantasy assembly dialect, complete with graphics via sdl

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
| `v0` | volatile 1 (clobbered by `CLL`/`RET`)                                |
| `v1` | volatile 2 (clobbered by `CLL`/`RET`)                                |
| `v2` | volatile 3 (used to store a bitmask of keypresses if graphics is on) |
| `bp` | block pointer                                                        |
| `ip` | instruction pointer                                                  |
| `sp` | stack pointer                                                        |

## instructions

`any = reg | label | imm`

| name  | operands                 | does                                                                                |
|-------|--------------------------|-------------------------------------------------------------------------------------|
| `lod` | `reg, any0, any1`        | `reg = ram[any0 + any1]`                                                            |
| `str` | `reg, any0, any1`        | `ram[any0 + any1] = reg`                                                            |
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
| `int` | `any`                    | see next                                                                            |

# interrupts
| name   | operands     | does                                                                                                          |
|--------|--------------|---------------------------------------------------------------------------------------------------------------|
| `exit` | `r0`         | exit with code `r0`                                                                                           |
| `xget` | `r0, r1, r2` | read a line of maximum `r2` bytes from address `r1` into stream `r0`, and write the characters read into `r4` |
| `zget` | `r0, r1, r2` | `xget`, but null terminated, and doesn't write to `r4`                                                        |
| `xput` | `r0, r1, r2` | print `r2` characters from address `r1` to stream `r0`, and write the characters printed into `r4`            |
| `zput` | `r0, r1`     | `xput`, but null terminated and doesn't write to `r4`                                                         |
| `inix` | `r0`         | initialize graphics, reading 256 rgb332 bytes starting from address `r0` to set palette                       |
| `init` |              | `inix`, but use default colors                                                                                |
| `rend` |              | render the screen, provided graphics is initialized                                                           |
| `dbug` |              | commence a dump of all registers                                                                              |
