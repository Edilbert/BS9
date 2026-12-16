# BS9 Reference Manual

*Deutsche Fassung: [MANUAL_de.md](MANUAL_de.md)*

BS9 (Bit Shift Assembler) is a cross-assembler for the Motorola **6809** and
the Hitachi **6309** CPU. It runs on any host with a standard C compiler
(Linux, macOS, Windows, ...) and produces binary images, Motorola S-records
or Sparrow files for machines such as the Thomson MO/TO series,
Dragon 32/64, Tandy CoCo or Commodore SuperPET.

This manual describes the assembler as implemented in `bs9.c`.

---

## Contents

1. [Building and installing](#1-building-and-installing)
2. [Running the assembler](#2-running-the-assembler)
3. [Source format](#3-source-format)
4. [Symbols and labels](#4-symbols-and-labels)
5. [Constants and expressions](#5-constants-and-expressions)
6. [Instructions and addressing modes](#6-instructions-and-addressing-modes)
7. [Directives (pseudo ops)](#7-directives-pseudo-ops)
8. [Data definition](#8-data-definition)
9. [Conditional assembly](#9-conditional-assembly)
10. [Macros](#10-macros)
11. [Modules and local symbols](#11-modules-and-local-symbols)
12. [Output files](#12-output-files)
13. [Listing format](#13-listing-format)
14. [Optimisation and passes](#14-optimisation-and-passes)
15. [Errors](#15-errors)
16. [Limits](#16-limits)
17. [Differences to other assemblers](#17-differences-to-other-assemblers)

[Appendix A: 6309 instruction set](#appendix-a-6309-instruction-set)  
[Appendix B: Postbytes](#appendix-b-postbytes)

---

## 1. Building and installing

```
gcc -o bs9 bs9.c -lm
```

or, with GNU make or BSD make:

```
make                 # builds bs9 and form9
sudo make install    # installs programs and manual pages
make syntax          # installs the vim syntax file 6809.vim
make WIN=y           # cross-compiles a Windows executable with MinGW
```

The default prefix is `/usr/local`. Programs go in `PREFIX/bin`.
Manual pages go in `PREFIX/share/man` on Linux, macOS and FreeBSD,
and in `PREFIX/man` on OpenBSD and NetBSD.
Override these paths with `make install PREFIX=...` or set `MANDIR`
for the manual pages alone. Use `DESTDIR` to stage a package.
Run `man bs9` to read the manual. If your system does not select
German automatically, use `man -M /usr/local/share/man/de bs9`
(adjust the path as needed).

---

## 2. Running the assembler

```
bs9 [options] <source>
```

If `<source>` has no extension of the form `.xxx`, the extension `.as9`
is appended: `bs9 hello` reads `hello.as9`.

### Options

| Option | Meaning |
|--------|---------|
| `-D name` / `-Dname` | Define symbol `name` with value 1 |
| `-D name=value` / `-Dname=value` | Define symbol `name` with `value` (any expression) |
| `-I path` / `-Ipath` | Include path, searched if an `INCLUDE` file is not found (only one) |
| `-i` | Ignore case of symbols (same as `CASE -` at the start) |
| `-l value` / `-lvalue` | Preset all memory with a byte value (`255`, `$FF` or `0xFF`) |
| `-m` | Motorola/Thomson code style: a blank ends the operand, the rest of the line is a comment |
| `-n` | Print source line numbers in the listing |
| `-o` | Do not optimise branches and jumps (see [section 14](#14-optimisation-and-passes)) |
| `-p` | Write the preprocessed source (macros expanded, conditionals resolved) to `<name>.pp` |
| `-q` | Quiet: print only errors |
| `-d` | Write debug information to `Debug.lst` |
| `-x` | Assemble a listing file: skip the hex columns in front of each line |
| `-h` | Print the option summary |

Symbols defined with `-D` can be tested with `IF`, `IFDEF` and `IFNDEF`.
Defining the same symbol again in the source with a different value, or
as a label, is an error.

### Files

| File | Content |
|------|---------|
| `<name>.as9` | Source |
| `<name>.ls9` | Listing with cross reference (always written) |
| `<name>.sym` | Symbol file |
| `<name>.pp`  | Preprocessed source (`-p`) |
| `Debug.lst`  | Debug output (`-d`) |

Binary output is not written automatically. It is requested in the source
with `STORE` (see [section 12](#12-output-files)).

The exit code is the number of errors (0 = success).

---

## 3. Source format

A source line has the form

```
[label[:]]  [mnemonic | directive | macro call]  [operand]  [; comment]
```

* Mnemonics, directives and register names are **not** case sensitive.
* Symbols are case sensitive unless `-i` or `CASE -` is used.
* A label may be indented. Every word at the start of a line that is not a
  mnemonic, directive, keyword or macro name is taken as a label. A
  misspelled mnemonic therefore becomes a label without an error message;
  check the symbol table for unused symbols.
* A colon after a label is optional and ignored.
* The maximum line length is 255 characters.

### Comments

| Form | Meaning |
|------|---------|
| `; text` | Comment to the end of the line (also after an instruction) |
| `*` at line start | Comment line, unless it is `* = address` |
| empty line | Ignored |
| line starting with `/*` or `\*` | Comment; also switches to `-m` code style |

Without `-m`, text after a complete instruction that is not preceded by
`;` is an error (`NOP 5`, `LDA $1234 junk`). With `-m` everything after the
first blank of the operand field is a comment.

---

## 4. Symbols and labels

Symbol names start with a letter, `_` or `.` and may contain letters,
digits, `_`, `.` and `$`. Names starting with `.` are local to the current
module (see [section 11](#11-modules-and-local-symbols)).

Mnemonics and directive names cannot be used as symbols.

### Defining symbols

```
LABEL     LDX  #0          ; LABEL = current program counter
TXTPTR    =    $21B8       ; constant
OLDPTR    EQU  $21BA       ; constant (same as =)
COUNT     SET  5           ; variable, may be assigned again with SET
RED       ENUM 1           ; enumeration: RED = 1
GREEN     ENUM             ; last ENUM value + 1 = 2
BLUE      ENUM             ; 3
CURSOR    BSS  2           ; CURSOR = BSS counter, BSS counter += 2
```

Rules:

* A label, `EQU`/`=`/`ENUM` constant or `BSS` label can be defined only
  once. A second definition at another place is reported together with
  the place of the first definition.
* `EQU`/`=` may repeat a definition only with the **same** value.
* `SET` variables may be reassigned at any time.
* An undefined symbol used in an expression is reported at the end of
  assembly; using it in code is an error.

### Special symbols

| Symbol | Value |
|--------|-------|
| `*` | Current program counter (in an operand position) |
| `&` | Current BSS counter |
| `?name` | Number of bytes of the data line labelled `name` (see below) |

`?name` gives the length of the `BYTE`, `FCB`, `FCC`, `WORD`, `FDB` or
`LONG` line at the address of `name`:

```
Msg     BYTE "Hello"
        LDB  #?Msg          ; LDB #5
```

---

## 5. Constants and expressions

All values are 32 bit signed integers. The value `$5A5AA5A5` is reserved
internally as the marker for undefined values and cannot be used.

### Constants

| Form | Example | Value |
|------|---------|-------|
| decimal | `100` | 100 |
| hexadecimal | `$FFD2` | $FFD2 |
| hexadecimal (suffix) | `0FFh`, `1234H` | max. 5 digits, must start with a digit |
| binary | `%10100101` | $A5 |
| binary with blanks | `%1010 0101` | $A5 |
| binary with symbols | `%..*.*.**` | `*` = 1, `.` = 0 |
| character | `'A'` | $41 |
| character escape | `'\n'` `'\r'` `'\a'` `'\e'` `'\0'` | 10, 13, 7, 27, 0 |
| apostrophe / backslash | `'\''` / `'\'` | $27 / $5C |
| multi character | `"AB"` | $4142 (1 to 4 characters, big endian) |

A decimal constant with a trailing `A`-`F` is an error ("leading $ for hex
missing").

### Operators

Unary operators:

| Operator | Meaning |
|----------|---------|
| `+` `-` | sign |
| `!` | logical NOT (result 0 or 1) |
| `~` | bitwise NOT |
| `<` | force direct / 8 bit mode (does **not** select the low byte) |
| `>` | force extended / 16 bit mode |
| `( )` `[ ]` | grouping (both kinds of brackets) |

Binary operators, highest priority first (same priority: left to right):

| Priority | Operators | Meaning |
|----------|-----------|---------|
| 11 | `*` `/` | multiplication, integer division |
| 10 | `+` `-` | addition, subtraction |
| 9  | `<<` `>>` | shift left, arithmetic shift right |
| 8  | `<` `<=` `>` `>=` | comparison (result 0 or 1) |
| 7  | `==` `!=` | equal, not equal |
| 6  | `&` | bitwise AND |
| 5  | `^` | bitwise XOR |
| 4  | `\|` | bitwise OR |
| 3  | `&&` | logical AND |
| 2  | `\|\|` | logical OR |

The priorities are the same as in C. Overflow of the 32 bit range,
division by zero and shifts by more than 31 bits are errors.

```
        LDX  #Table+2*[LEN-1]
        LDA  #(MASK & $F0) >> 4
        FDB  *-Start
```

---

## 6. Instructions and addressing modes

### CPU selection

```
CPU = 6309          ; full 6309 instruction set (default)
CPU = 6809          ; 6809 only: 6309 instructions and registers are errors
```

The CPU setting is reset to 6309 at the start of every pass.

### Addressing modes

| Mode | Syntax | Example |
|------|--------|---------|
| Inherent | – | `NOP`, `CLRA`, `PSHSW` |
| Immediate | `#value` | `LDA #$20`, `LDD #1000`, `LDQ #$12345678` |
| Direct | `address` (high byte = DP) | `LDA $12` |
| Extended | `address` | `LDA $1234` |
| Forced direct | `<address` | `LDA <$12` |
| Forced extended | `>address` | `LDA >$0012` |
| Extended indirect | `[address]` | `JMP [$FFFE]` |
| Relative | `label` | `BNE Loop` |
| Register | `reg,reg` | `TFR A,B` |
| Register list | `reg,reg,...` | `PSHS A,B,X` |
| Indexed | see below | `LDA 5,X` |

**Direct or extended** is chosen automatically: an address whose high
byte equals the value set with `SETDP` (default 0) uses direct mode,
otherwise extended mode. A forward reference uses extended mode until the
value is known.

**Immediate values** are checked: 8 bit registers accept -128..255,
16 bit registers -32768..65535. `LDQ #` takes a 32 bit value or a real
constant (`LDQ #1.5`, see `REAL`).

### Indexed addressing

Index registers: `X`, `Y`, `U`, `S`; on the 6309 also `W` (with
restrictions, see table).

| Syntax | Meaning |
|--------|---------|
| `,R` | no offset |
| `n,R` | constant offset (5, 8 or 16 bit chosen automatically) |
| `<n,R` | forced 8 bit offset (-128..127, otherwise error) |
| `>n,R` | forced 16 bit offset |
| `A,R` `B,R` `D,R` | accumulator offset |
| `E,R` `F,R` `W,R` | accumulator offset (6309) |
| `,R+` `,R++` | post increment by 1 / 2 |
| `,-R` `,--R` | pre decrement by 1 / 2 |
| `label,PCR` | program counter relative: offset = label - next instruction |
| `n,PC` | program counter with constant offset `n` |
| `[...]` | indirect form of all the above except `,R+`, `,-R` and 5 bit offsets |
| `,W` `,W++` `,--W` `n,W` | W register (6309), also indirect `[,W]` etc. |

An offset of 0 (`0,X`) is assembled as `,X`. The W register has only a
16 bit offset; `<n,W` is an error.

### Register to register

`TFR`, `EXG` and the 6309 instructions `ADDR`, `ADCR`, `SUBR`, `SBCR`,
`ANDR`, `ORR`, `EORR`, `CMPR` take two registers:

```
D X Y U S PC W V A B CC DP 0 E F      (6309)
D X Y U S PC     A B CC DP            (6809)
```

The sizes of the registers are not checked.

### Push and pull

```
PSHS A,B,X,PC
PULU CC,DP,Y
PSHS ALL              ; all registers ($FF)
```

`PSHS`/`PULS` cannot push `S`, `PSHU`/`PULU` cannot push `U`.

### 6309 block transfer

```
TFM X+,Y+             ; increment source and destination
TFM X-,Y-             ; decrement both
TFM X+,Y              ; increment source only
TFM X,Y+              ; increment destination only
```

Registers: `D`, `X`, `Y`, `U`, `S`.

### 6309 memory immediate (AIM, OIM, EIM, TIM)

```
AIM #$FE,$40          ; direct
AIM #$FE,$1234        ; extended
AIM #$FE,5,X          ; indexed
AIM #$FE,[,X]         ; indirect
```

### 6309 bit operations

`BAND`, `BIAND`, `BOR`, `BIOR`, `BEOR`, `BIEOR`, `LDBT`, `STBT`:

Two syntaxes are accepted:

```
BAND  A.1,$40.3       ; dot form: register A bit 1, memory bit 3 at $40
LDBT  CC.0,$12.7
BAND  A,3,1,$40       ; comma form: r,sourceBit,destBit,address
LDBT  A,5,1,$40       ; memory bit 5 -> bit 1 of A
STBT  A,5,1,$40       ; bit 5 of A -> memory bit 1
```

The comma form `r,sBit,dBit,addr` is the syntax of the HD6309 Technical
Reference, Atkinson's reference, CCASM and the MAME disassembler. The two
bit numbers are copied into the postbyte in the given order (`RR SSS DDD`).
The source bit is the memory bit for `LDBT` and the logical operations, and
the register bit for `STBT`. Bit numbers may be expressions.

In the dot form the register with its bit always comes first, followed by
the address with the memory bit; BS9 places the bits into the postbyte as
required by the instruction. `STBT A.5,$40.1` and `STBT A,5,1,$40` produce
the same code. The encoding matches MAME and Atkinson.

Registers: `CC`, `A`, `B`. The address must be in the range 0..255
(direct page offset).

### Extra instructions

These pseudo instructions are available with `CPU = 6309`:

| Instruction | Code generated |
|-------------|----------------|
| `CLRX` | `LDX #0` |
| `CLRY` | `SUBR Y,Y` |
| `DECX` / `INCX` | `LEAX -1,X` / `LEAX 1,X` |
| `DECY` / `INCY` | `LEAY -1,Y` / `LEAY 1,Y` |

---

## 7. Directives (pseudo ops)

### Program counter and memory layout

| Directive | Meaning |
|-----------|---------|
| `ORG addr` | Set program counter (0..$10000) |
| `* = addr` | Same as `ORG` |
| `& = addr` | Set BSS counter |
| `label BSS n` | `label` = BSS counter, BSS counter += n (1..32767) |
| `BSS n` | BSS counter += n |
| `RMB n` / `DS n` | Reserve n bytes (program counter += n, memory unchanged) |
| `ALIGN n` | Align program counter to a multiple of n, fill with `NOP` ($12) |
| `ALIGN n (v)` / `ALIGN * n (v)` | Same, fill with byte v |
| `ALIGN & n` / `ALIGN & n (v)` | Align BSS counter, fill with the `-l` value or v |
| `SECT LOC=addr` | Set program counter |
| `SETDP n` | Assume direct page register = n (0..255, or an address $nn00) |
| `CPU = 6809` / `CPU = 6309` | Select instruction set |

The program counter must be set before the first code or data byte.

### Files

| Directive | Meaning |
|-----------|---------|
| `INCLUDE "file"` | Assemble another source file (nesting up to 99) |
| `LOAD addr,"file"` | Load a binary file to `addr` (program counter unchanged) |
| `LOAD "file"` | Load a binary file to the program counter and advance it |
| `STORE start,length,"file"[,format[,entry]]` | Write a binary file, see [section 12](#12-output-files) |

### Listing and assembly control

| Directive | Meaning |
|-----------|---------|
| `LIST +` / `LIST -` | Switch listing on / off |
| `MACLIST ON` / `MACLIST OFF` | List / do not list expanded macro lines (also `1` / `0`) |
| `CASE +` / `CASE -` | Symbols case sensitive / not case sensitive |
| `SIZE` | Print the size of the current module in the listing |
| `END` | Stop assembly (in an include file: end of that file) |
| `#error text` | Stop with an error message (normally inside `IF`) |
| `TTL`, `EXTERN`, `INTERN` | Ignored |
| `FORMLN n` | Lines per page (inactive) |

---

## 8. Data definition

| Directive | Meaning |
|-----------|---------|
| `BYTE`  | Bytes, strings; values outside -128..255 are stored as 16 bit words |
| `FCB` / `DB` | Bytes and strings; every value is one byte (-128..255) |
| `FCC` | Strings (same rules as `BYTE`) |
| `BHEX` | Like `BYTE`, but numbers are hexadecimal without `$` |
| `WORD` / `FDB` / `DW` | 16 bit words, big endian (-32768..65535) |
| `LONG` | 32 bit values, big endian |
| `REAL` | 32 bit floating point values |
| `FILL n (v)` | n bytes with value v |
| `BITS` | One byte from 8 bit symbols |
| `C5TO3` | Packed 5 bit characters |
| `CMAP` | One byte from 8 bit symbols (character maps) |

```
Text    BYTE  "Hello",13,0           ; 48 65 6C 6C 6F 0D 00
        BYTE  1,$1234                ; 01 12 34
        FCB   $20,"Example",0        ; 20 45 78 61 6D 70 6C 65 00
        FCB   300                    ; error: out of range
Table   WORD  Start,Stop,$0200       ; 16 bit addresses
        LONG  1000000                ; 00 0F 42 40
        FILL  16 ($FF)               ; 16 x $FF
        FILL  $A000-* (0)            ; fill up to $9FFF
        BHEX  20,FF,0D               ; 20 FF 0D
```

### Strings

Strings are enclosed in `"`. Escape sequences:

| Escape | Value | Escape | Value |
|--------|-------|--------|-------|
| `\r` | 13 (CR) | `\e` | 27 (ESC) |
| `\n` | 10 (LF) | `\0` | 0 |
| `\t` | 9 (TAB) | `\b` | 29 (bold colour) |
| `\f` | 12 (FF) | `\s` | 28 (standard colour) |
| `\a` | 7 (BEL) | `\x` | x for any other character |

A `^` after the closing quote sets bit 7 of the last character:
`FCC "AB"^` gives `41 C2`.

Special items in `BYTE`, `FCB` and `FCC`:

| Item | Meaning |
|------|---------|
| `$DATE` | Assembly date as text, e.g. `17-Nov-2026` |
| `#"ABC"` | Hashed ASCII: 3 characters `@`..`Z` packed into a 16 bit word (base 27) |

### REAL

`REAL` stores a 4 byte floating point value: one exponent byte (excess
$80) and a 24 bit mantissa with the sign in bit 7 of the first mantissa
byte (Microsoft BASIC format).

```
        REAL  1.0                    ; 81 00 00 00
        REAL  -0.5                   ; 80 80 00 00
        REAL  cosd(60)               ; cosine of 60 degrees
        REAL  $81490FDB              ; hex bytes
```

### BITS, CMAP

Eight symbols, `*` for 1 and `.` for 0, separated by blanks:

```
        BITS  * . * . * . * .        ; $AA
```

### C5TO3

Packs 4 characters into 20 bits and a type letter into bits 20..22,
giving 3 bytes. Allowed characters: `?`, blank, `A`..`Z`, `2`, `3`.
Type letters: `C`=1, `D`=2, `R`=3, `W`=4, others 0.

```
        C5TO3 "ABCDC"                ; 12 90 62
```

---

## 9. Conditional assembly

```
IF expression        ; true if expression is defined and not 0
IFDEF symbol         ; true if symbol is defined
IFNDEF symbol        ; true if symbol is not defined
ELSE
ENDIF
```

* Conditions can be nested up to 9 levels.
* An undefined symbol in `IF` counts as false.
* The old syntax `#if`, `#ifdef`, `#else`, `#endif` is accepted.
* `ELSE` without `IF` and a missing `ENDIF` are errors.

```
IFDEF MO5
        STA  $A7C0
ELSE
        STA  $E7C0
ENDIF

IF (MAXLEN & $FF00)
        #error This code is 8 bit only, MAXLEN too large!
ENDIF
```

Symbols for conditional assembly can be defined on the command line:
`bs9 -DMO5 os` or `bs9 -DVERSION=3 os`.

---

## 10. Macros

### Definition

```
MACRO Name(Arg1, Arg2, ...)
        ...
ENDM

MACRO Name                     ; macro without arguments
        ...
ENDM
```

### Call

```
        Name(value1, value2)
Label   Name(value1, value2)   ; label before a macro call
```

Example:

```
MACRO PrintString(Message)
        LDX   #Message
        LDB   #?Message
        JSR   PrintN
ENDM

OK      BYTE "\nOK\n"
        PrintString(OK)
```

expands to

```
        LDX   #OK
        LDB   #4
        JSR   PrintN
```

Rules:

* Up to 10 arguments. The number of arguments in a call must match the
  definition.
* Arguments may contain balanced parentheses, strings and characters in
  quotes, and commas inside them.
* An argument name is replaced where it appears as a whole word (not
  part of a longer name of letters, digits, `_`, `.`, `$`). Replacement
  also happens in strings and comments.
* Macros may call other macros (nesting up to 9 levels), but not
  themselves. A macro definition cannot contain another definition.
* Macro names must not be mnemonics, directives or keywords.
* The character `` ` `` cannot be used inside a macro definition.
* An expanded line must not be longer than 255 characters.
* A label inside a macro body is defined at every call: a macro with a
  label can be called only once. Use local labels in different modules
  for macros that are called several times.

`MACLIST OFF` suppresses the expanded lines in the listing.

---

## 11. Modules and local symbols

```
MODULE Delay              ; or SUBROUTINE Delay
.loop   LEAX -1,X
        BNE  .loop
        RTS
ENDMOD                    ; or ENDSUB
```

`MODULE name` defines the label `name` at the current address and opens
a scope. Symbols starting with `.` inside the scope get the module name
as prefix: `.loop` becomes `Delay.loop`. The same local name can be used
in other modules. From outside a local symbol is accessed with its full
name (`Delay.loop`).

Local symbols can be used only inside a module.

`ENDMOD` prints the size of the module in the listing.

---

## 12. Output files

```
STORE start,length,"file"[,format[,entry]]
```

| Format | Output |
|--------|--------|
| `BIN` (default) | Raw binary. With `entry` given: a 2 byte big endian load address (`start`) precedes the data |
| `S19` / `SREC` | Motorola S-records: S0 header, S1 data records (32 bytes), S5 record count, S9 start address if `entry` is given. Lines end with CR LF. Without an extension in the file name `.S19` is appended |
| `SPARROW` | 8 byte header (`S`, 3 byte start address, 2 byte length, 2 byte checksum) followed by the data |

```
STORE $E000,$2000,"basic.rom"            ; 8 KB binary
STORE Start,End-Start,"prog.bin",bin,1   ; binary with load address
STORE Start,End-Start,"prog.s19",s19,Main ; S-records, start address Main
```

Up to 20 `STORE` commands are possible. The files are written after
successful assembly; the range must lie inside 64 KB.

### Symbol file

`<name>.sym` contains the number of symbols, a checksum line
(16 bit sum of the bytes $8000..$FFFF) and one line per symbol:

```
    9
C 0000 Checksum
  0001 FOO
B 0300 X
M 2002 Mod
  2007 Later
```

The first column is the type: `B` = BSS label, `M` = module,
`D` = defined with `-D`, blank = other.

---

## 13. Listing format

```
  27 9ff6   b6    fe30         LDA     IO_SDCARD
  28 9ff9 1034 8e              ANDR    A,E       ; test IO_INCD#
  29 9ffc   27      06         BEQ     +
  ^  ^    ^    ^  ^            ^       ^         ^
  |  |    |    |  |            |       |         \- comment
  |  |    |    |  |            |       \----------- operand
  |  |    |    |  |            \------------------- mnemonic
  |  |    |    |  \----- address/value operand (word or byte)
  |  |    |    \-------- postbyte
  |  |    \------------- opcode (byte or word)
  |  \------------------ program address
  \--------------------- line number (option -n)
```

Other lines show the value of the definition (constants, `BSS`, `SETDP`,
`CPU`), `TRUE`/`FALSE` for conditions and `SKIP` for lines in false
conditional blocks.

At the end the listing contains the symbol table three times:

1. all symbols sorted by value,
2. symbols with values $0000..$00FF sorted by number of references,
3. symbols with values $0000..$4000 sorted by number of references.

Each entry shows name, value, `L` for constants (EQU, SET, ENUM) and the
line numbers of the definition (marked `D`) and of all references.

With `-x` a listing file can be assembled again: the hex columns in front
of the source text are skipped.

---

## 14. Optimisation and passes

BS9 assembles in up to 10 passes until no label changes its value, then
generates code in a final pass.

By default branches and jumps are optimised:

* Long branches (`LBRA`, `LBEQ`, ...) are made short if the target is in
  range.
* Short branches out of range are made long (`BRA` → `LBRA`,
  `BEQ` → `LBEQ`, ...).
* `JMP` and `JSR` with a target in short branch range become `BRA` and
  `BSR`. `JMP >label` and `JSR >label` are never changed.

With `-o` long branches stay long and `JMP`/`JSR` stay unchanged. Short
branches out of range are still made long.

---

## 15. Errors

Most errors stop the assembly immediately. The message shows the file,
the line number, the source line and a marker at the position of the
error:

```
*** Error in file test.as9 line 12:
Junk after operand
 lda $1234 junk
```

Undefined symbols are listed at the end and counted as errors. The exit
code of `bs9` is the number of errors.

Typical errors:

| Message | Cause |
|---------|-------|
| `Label [X] already defined in file F line N` | Second definition of a label or constant |
| `Multiple assignments for label [X]` | `EQU` with a different value |
| `Phase error label [X]` | Label value differs in the final pass |
| `Use of an undefined label` | Undefined symbol in code |
| `Immediate value out of range` | Value does not fit the register |
| `8 bit offset out of range` | `<n,R` with n outside -128..127 |
| `FCB value ... out of range` | `FCB` value outside -128..255 (use `BYTE`) |
| `Junk after operand` | Text after a complete operand without `;` |
| `6309 instruction not allowed with CPU = 6809` | 6309 code in 6809 mode |
| `Undefined program counter (missing ORG)` | Code before the first `ORG` |

---

## 16. Limits

| Item | Limit |
|------|-------|
| Line length | 255 characters (also for expanded macro lines) |
| Symbols | 8000 |
| Macros | 200 |
| Macro arguments | 10 |
| Macro nesting | 9 levels |
| Conditional nesting | 9 levels |
| Include nesting | 99 levels |
| `STORE` commands | 20 |
| Passes | 10 |
| Address space | 64 KB |

---

## 17. Differences to other assemblers

Compared with lwasm and the Motorola assembler:

* `BYTE` stores values outside the byte range as 16 bit words. `FCB`
  stores single bytes but reports values outside -128..255 as an error
  (lwasm truncates them silently).
* Strings are allowed in `FCB`; `FCB "AB"` stores two bytes.
* `FCC` supports escape sequences and additional values, but not arbitrary
  delimiters (`FCC /text/` is not supported).
* Short branches out of range are extended automatically.
* Bit operations can be written in dot form `BAND A.1,$40.3` or in comma
  form `BAND A,3,1,$40` (lwasm, Atkinson, CCASM) and expect an address
  0..255.
* Additional operators `<<`, `>>`, `!`, `==`, `!=`, `<`, `<=`, `>`, `>=`,
  `&&`, `||`.
* Additional features: macros with arguments, `MODULE` scopes, `ENUM`,
  `BSS`, `?name`, `PSHS ALL`, `BHEX`, `C5TO3`, `REAL`, `$DATE`,
  hashed ASCII.

---

## Appendix A: 6309 instruction set

All 6309 instructions in alphabetical order. The list includes the 6809
instructions; those available only on the 6309 are marked † (with `CPU = 6809`
BS9 reports them as errors). The opcodes are taken from BS9's instruction
table.

**Columns.** *Imm*, *Dir*, *Idx*, *Ext*: opcode for immediate, direct,
indexed and extended addressing. Indexed addressing is followed by the
postbyte (see [Appendix B](#appendix-b-postbytes)).
*Other*: inherent, `r` = register postbyte (Appendix B), `rel` = relative address.
Four digit opcodes start with the prefix `$10` or `$11`.

**Flags** `HNZVC`: `↕` set according to the result, `0`/`1` cleared/set,
`-` unchanged, `?` undefined, `CC` = CC is written directly. The flags E, F
and I are changed only by interrupts, `SWI`, `CWAI`, `RTI` and instructions
with CC as target.

**Operands.** `M` = memory byte (or immediate value), `M:M+1` = 16 bit
word, `M:M+3` = 32 bit value, `#` = immediate value, `r0,r1` = registers in
the postbyte (`ADDR r0,r1`), `r.d`, `M.s` etc. = bit of the register
(CC, A, B) or of the direct page address, `s` = source bit, `d` =
destination bit; in comma form `r,s,d,addr` (see
[6309 bit operations](#6309-bit-operations)), Q = D:W (D high word).

Cycle counts are not listed (see Atkinson, *Motorola 6809 and Hitachi 6309
Programmer's Reference*). The BS9 extra instructions `CLRX`, `CLRY`,
`DECX`, `DECY`, `INCX`, `INCY` are described in [Extra instructions](#extra-instructions).

| Instr. | Imm | Dir | Idx | Ext | Other | HNZVC | Operation |
|--------|-----|-----|-----|-----|-------|-------|-----------|
| `ABX` |  |  |  |  | 3A | `-----` | X ← X + B (unsigned) |
| `ADCA` | 89 | 99 | A9 | B9 |  | `↕↕↕↕↕` | A ← A + M + C |
| `ADCB` | C9 | D9 | E9 | F9 |  | `↕↕↕↕↕` | B ← B + M + C |
| `ADCD`† | 1089 | 1099 | 10A9 | 10B9 |  | `-↕↕↕↕` | D ← D + M:M+1 + C |
| `ADCR`† |  |  |  |  | 1031 r | `-↕↕↕↕` | r1 ← r1 + r0 + C |
| `ADDA` | 8B | 9B | AB | BB |  | `↕↕↕↕↕` | A ← A + M |
| `ADDB` | CB | DB | EB | FB |  | `↕↕↕↕↕` | B ← B + M |
| `ADDD` | C3 | D3 | E3 | F3 |  | `-↕↕↕↕` | D ← D + M:M+1 |
| `ADDE`† | 118B | 119B | 11AB | 11BB |  | `↕↕↕↕↕` | E ← E + M |
| `ADDF`† | 11CB | 11DB | 11EB | 11FB |  | `↕↕↕↕↕` | F ← F + M |
| `ADDR`† |  |  |  |  | 1030 r | `-↕↕↕↕` | r1 ← r1 + r0 |
| `ADDW`† | 108B | 109B | 10AB | 10BB |  | `-↕↕↕↕` | W ← W + M:M+1 |
| `AIM`† |  | 02 | 62 | 72 |  | `-↕↕0-` | M ← M AND # |
| `ANDA` | 84 | 94 | A4 | B4 |  | `-↕↕0-` | A ← A AND M |
| `ANDB` | C4 | D4 | E4 | F4 |  | `-↕↕0-` | B ← B AND M |
| `ANDCC` | 1C |  |  |  |  | `CC` | CC ← CC AND # |
| `ANDD`† | 1084 | 1094 | 10A4 | 10B4 |  | `-↕↕0-` | D ← D AND M:M+1 |
| `ANDR`† |  |  |  |  | 1034 r | `-↕↕0-` | r1 ← r1 AND r0 |
| `ASL` |  | 08 | 68 | 78 |  | `?↕↕↕↕` | M: shift left, b7 → C |
| `ASLA` |  |  |  |  | 48 | `?↕↕↕↕` | A: shift left, b7 → C |
| `ASLB` |  |  |  |  | 58 | `?↕↕↕↕` | B: shift left, b7 → C |
| `ASLD`† |  |  |  |  | 1048 | `-↕↕↕↕` | D: shift left, b15 → C |
| `ASR` |  | 07 | 67 | 77 |  | `?↕↕-↕` | M: arithmetic shift right, b0 → C |
| `ASRA` |  |  |  |  | 47 | `?↕↕-↕` | A: arithmetic shift right, b0 → C |
| `ASRB` |  |  |  |  | 57 | `?↕↕-↕` | B: arithmetic shift right, b0 → C |
| `ASRD`† |  |  |  |  | 1047 | `-↕↕-↕` | D: arithmetic shift right, b0 → C |
| `BAND`† |  | 1130 |  |  |  | `-----` | r.d ← r.d AND M.s |
| `BCC` |  |  |  |  | 24 rel | `-----` | branch (8 bit) if C = 0 |
| `BCS` |  |  |  |  | 25 rel | `-----` | branch (8 bit) if C = 1 |
| `BEOR`† |  | 1134 |  |  |  | `-----` | r.d ← r.d XOR M.s |
| `BEQ` |  |  |  |  | 27 rel | `-----` | branch (8 bit) if Z = 1 |
| `BGE` |  |  |  |  | 2C rel | `-----` | branch (8 bit) if N XOR V = 0 (≥) |
| `BGT` |  |  |  |  | 2E rel | `-----` | branch (8 bit) if Z OR (N XOR V) = 0 (>) |
| `BHI` |  |  |  |  | 22 rel | `-----` | branch (8 bit) if C OR Z = 0 (>, unsigned) |
| `BHS` |  |  |  |  | 24 rel | `-----` | branch (8 bit) if C = 0 (≥, unsigned), = BCC |
| `BIAND`† |  | 1131 |  |  |  | `-----` | r.d ← r.d AND NOT M.s |
| `BIEOR`† |  | 1135 |  |  |  | `-----` | r.d ← r.d XOR NOT M.s |
| `BIOR`† |  | 1133 |  |  |  | `-----` | r.d ← r.d OR NOT M.s |
| `BITA` | 85 | 95 | A5 | B5 |  | `-↕↕0-` | A AND M (flags only) |
| `BITB` | C5 | D5 | E5 | F5 |  | `-↕↕0-` | B AND M (flags only) |
| `BITD`† | 1085 | 1095 | 10A5 | 10B5 |  | `-↕↕0-` | D AND M:M+1 (flags only) |
| `BITMD`† | 113C |  |  |  |  | `--↕--` | test MD AND # (bits 6, 7), tested bits are cleared |
| `BLE` |  |  |  |  | 2F rel | `-----` | branch (8 bit) if Z OR (N XOR V) = 1 (≤) |
| `BLO` |  |  |  |  | 25 rel | `-----` | branch (8 bit) if C = 1 (<, unsigned), = BCS |
| `BLS` |  |  |  |  | 23 rel | `-----` | branch (8 bit) if C OR Z = 1 (≤, unsigned) |
| `BLT` |  |  |  |  | 2D rel | `-----` | branch (8 bit) if N XOR V = 1 (<) |
| `BMI` |  |  |  |  | 2B rel | `-----` | branch (8 bit) if N = 1 |
| `BNE` |  |  |  |  | 26 rel | `-----` | branch (8 bit) if Z = 0 |
| `BOR`† |  | 1132 |  |  |  | `-----` | r.d ← r.d OR M.s |
| `BPL` |  |  |  |  | 2A rel | `-----` | branch (8 bit) if N = 0 |
| `BRA` |  |  |  |  | 20 rel | `-----` | branch (8 bit), always |
| `BRN` |  |  |  |  | 21 rel | `-----` | branch (8 bit), never (NOP) |
| `BSR` |  |  |  |  | 8D rel | `-----` | push PC on S, PC ← PC + rel8 |
| `BVC` |  |  |  |  | 28 rel | `-----` | branch (8 bit) if V = 0 |
| `BVS` |  |  |  |  | 29 rel | `-----` | branch (8 bit) if V = 1 |
| `CLR` |  | 0F | 6F | 7F |  | `-0100` | M ← 0 |
| `CLRA` |  |  |  |  | 4F | `-0100` | A ← 0 |
| `CLRB` |  |  |  |  | 5F | `-0100` | B ← 0 |
| `CLRD`† |  |  |  |  | 104F | `-0100` | D ← 0 |
| `CLRE`† |  |  |  |  | 114F | `-0100` | E ← 0 |
| `CLRF`† |  |  |  |  | 115F | `-0100` | F ← 0 |
| `CLRW`† |  |  |  |  | 105F | `-0100` | W ← 0 |
| `CMPA` | 81 | 91 | A1 | B1 |  | `?↕↕↕↕` | A − M (flags only) |
| `CMPB` | C1 | D1 | E1 | F1 |  | `?↕↕↕↕` | B − M (flags only) |
| `CMPD` | 1083 | 1093 | 10A3 | 10B3 |  | `-↕↕↕↕` | D − M:M+1 (flags only) |
| `CMPE`† | 1181 | 1191 | 11A1 | 11B1 |  | `?↕↕↕↕` | E − M (flags only) |
| `CMPF`† | 11C1 | 11D1 | 11E1 | 11F1 |  | `?↕↕↕↕` | F − M (flags only) |
| `CMPR`† |  |  |  |  | 1037 r | `-↕↕↕↕` | r1 − r0 (flags only) |
| `CMPS` | 118C | 119C | 11AC | 11BC |  | `-↕↕↕↕` | S − M:M+1 (flags only) |
| `CMPU` | 1183 | 1193 | 11A3 | 11B3 |  | `-↕↕↕↕` | U − M:M+1 (flags only) |
| `CMPW`† | 1081 | 1091 | 10A1 | 10B1 |  | `-↕↕↕↕` | W − M:M+1 (flags only) |
| `CMPX` | 8C | 9C | AC | BC |  | `-↕↕↕↕` | X − M:M+1 (flags only) |
| `CMPY` | 108C | 109C | 10AC | 10BC |  | `-↕↕↕↕` | Y − M:M+1 (flags only) |
| `COM` |  | 03 | 63 | 73 |  | `-↕↕01` | M ← NOT M |
| `COMA` |  |  |  |  | 43 | `-↕↕01` | A ← NOT A |
| `COMB` |  |  |  |  | 53 | `-↕↕01` | B ← NOT B |
| `COMD`† |  |  |  |  | 1043 | `-↕↕01` | D ← NOT D |
| `COME`† |  |  |  |  | 1143 | `-↕↕01` | E ← NOT E |
| `COMF`† |  |  |  |  | 1153 | `-↕↕01` | F ← NOT F |
| `COMW`† |  |  |  |  | 1053 | `-↕↕01` | W ← NOT W |
| `CWAI` | 3C |  |  |  |  | `CC` | CC ← CC AND #, push all, wait for interrupt |
| `DAA` |  |  |  |  | 19 | `-↕↕?↕` | decimal adjust A |
| `DEC` |  | 0A | 6A | 7A |  | `-↕↕↕-` | M ← M − 1 |
| `DECA` |  |  |  |  | 4A | `-↕↕↕-` | A ← A − 1 |
| `DECB` |  |  |  |  | 5A | `-↕↕↕-` | B ← B − 1 |
| `DECD`† |  |  |  |  | 104A | `-↕↕↕-` | D ← D − 1 |
| `DECE`† |  |  |  |  | 114A | `-↕↕↕-` | E ← E − 1 |
| `DECF`† |  |  |  |  | 115A | `-↕↕↕-` | F ← F − 1 |
| `DECW`† |  |  |  |  | 105A | `-↕↕↕-` | W ← W − 1 |
| `DIVD`† | 118D | 119D | 11AD | 11BD |  | `-↕↕↕↕` | B ← D ÷ M, A ← remainder (signed) ² |
| `DIVQ`† | 118E | 119E | 11AE | 11BE |  | `-↕↕↕↕` | W ← Q ÷ M:M+1, D ← remainder (signed) ² |
| `EIM`† |  | 05 | 65 | 75 |  | `-↕↕0-` | M ← M XOR # |
| `EORA` | 88 | 98 | A8 | B8 |  | `-↕↕0-` | A ← A XOR M |
| `EORB` | C8 | D8 | E8 | F8 |  | `-↕↕0-` | B ← B XOR M |
| `EORD`† | 1088 | 1098 | 10A8 | 10B8 |  | `-↕↕0-` | D ← D XOR M:M+1 |
| `EORR`† |  |  |  |  | 1036 r | `-↕↕0-` | r1 ← r1 XOR r0 |
| `EXG` |  |  |  |  | 1E r | `-----` | exchange registers (CC as target changes flags) |
| `INC` |  | 0C | 6C | 7C |  | `-↕↕↕-` | M ← M + 1 |
| `INCA` |  |  |  |  | 4C | `-↕↕↕-` | A ← A + 1 |
| `INCB` |  |  |  |  | 5C | `-↕↕↕-` | B ← B + 1 |
| `INCD`† |  |  |  |  | 104C | `-↕↕↕-` | D ← D + 1 |
| `INCE`† |  |  |  |  | 114C | `-↕↕↕-` | E ← E + 1 |
| `INCF`† |  |  |  |  | 115C | `-↕↕↕-` | F ← F + 1 |
| `INCW`† |  |  |  |  | 105C | `-↕↕↕-` | W ← W + 1 |
| `JMP` |  | 0E | 6E | 7E |  | `-----` | PC ← address |
| `JSR` |  | 9D | AD | BD |  | `-----` | push PC on S, PC ← address |
| `LBCC` |  |  |  |  | 1024 rel | `-----` | branch (16 bit) if C = 0 |
| `LBCS` |  |  |  |  | 1025 rel | `-----` | branch (16 bit) if C = 1 |
| `LBEQ` |  |  |  |  | 1027 rel | `-----` | branch (16 bit) if Z = 1 |
| `LBGE` |  |  |  |  | 102C rel | `-----` | branch (16 bit) if N XOR V = 0 (≥) |
| `LBGT` |  |  |  |  | 102E rel | `-----` | branch (16 bit) if Z OR (N XOR V) = 0 (>) |
| `LBHI` |  |  |  |  | 1022 rel | `-----` | branch (16 bit) if C OR Z = 0 (>, unsigned) |
| `LBHS` |  |  |  |  | 1024 rel | `-----` | branch (16 bit) if C = 0 (≥, unsigned), = LBCC |
| `LBLE` |  |  |  |  | 102F rel | `-----` | branch (16 bit) if Z OR (N XOR V) = 1 (≤) |
| `LBLO` |  |  |  |  | 1025 rel | `-----` | branch (16 bit) if C = 1 (<, unsigned), = LBCS |
| `LBLS` |  |  |  |  | 1023 rel | `-----` | branch (16 bit) if C OR Z = 1 (≤, unsigned) |
| `LBLT` |  |  |  |  | 102D rel | `-----` | branch (16 bit) if N XOR V = 1 (<) |
| `LBMI` |  |  |  |  | 102B rel | `-----` | branch (16 bit) if N = 1 |
| `LBNE` |  |  |  |  | 1026 rel | `-----` | branch (16 bit) if Z = 0 |
| `LBPL` |  |  |  |  | 102A rel | `-----` | branch (16 bit) if N = 0 |
| `LBRA` |  |  |  |  | 16 rel | `-----` | branch (16 bit), always |
| `LBRN` |  |  |  |  | 1021 rel | `-----` | branch (16 bit), never (NOP) |
| `LBSR` |  |  |  |  | 17 rel | `-----` | push PC on S, PC ← PC + rel16 |
| `LBVC` |  |  |  |  | 1028 rel | `-----` | branch (16 bit) if V = 0 |
| `LBVS` |  |  |  |  | 1029 rel | `-----` | branch (16 bit) if V = 1 |
| `LDA` | 86 | 96 | A6 | B6 |  | `-↕↕0-` | A ← M |
| `LDB` | C6 | D6 | E6 | F6 |  | `-↕↕0-` | B ← M |
| `LDBT`† |  | 1136 |  |  |  | `-----` | r.d ← M.s |
| `LDD` | CC | DC | EC | FC |  | `-↕↕0-` | D ← M:M+1 |
| `LDE`† | 1186 | 1196 | 11A6 | 11B6 |  | `-↕↕0-` | E ← M |
| `LDF`† | 11C6 | 11D6 | 11E6 | 11F6 |  | `-↕↕0-` | F ← M |
| `LDMD`† | 113D |  |  |  |  | `-----` | MD ← # (bit 0: native mode, bit 1: FIRQ like IRQ) |
| `LDQ`† | CD | 10DC | 10EC | 10FC |  | `-↕↕0-` | Q ← M:M+3 ¹ |
| `LDS` | 10CE | 10DE | 10EE | 10FE |  | `-↕↕0-` | S ← M:M+1 |
| `LDU` | CE | DE | EE | FE |  | `-↕↕0-` | U ← M:M+1 |
| `LDW`† | 1086 | 1096 | 10A6 | 10B6 |  | `-↕↕0-` | W ← M:M+1 |
| `LDX` | 8E | 9E | AE | BE |  | `-↕↕0-` | X ← M:M+1 |
| `LDY` | 108E | 109E | 10AE | 10BE |  | `-↕↕0-` | Y ← M:M+1 |
| `LEAS` |  |  | 32 |  |  | `-----` | S ← effective address |
| `LEAU` |  |  | 33 |  |  | `-----` | U ← effective address |
| `LEAX` |  |  | 30 |  |  | `--↕--` | X ← effective address |
| `LEAY` |  |  | 31 |  |  | `--↕--` | Y ← effective address |
| `LSL` |  | 08 | 68 | 78 |  | `?↕↕↕↕` | = ASL |
| `LSLA` |  |  |  |  | 48 | `?↕↕↕↕` | = ASLA |
| `LSLB` |  |  |  |  | 58 | `?↕↕↕↕` | = ASLB |
| `LSLD`† |  |  |  |  | 1048 | `-↕↕↕↕` | = ASLD |
| `LSR` |  | 04 | 64 | 74 |  | `-0↕-↕` | M: logical shift right, b0 → C |
| `LSRA` |  |  |  |  | 44 | `-0↕-↕` | A: logical shift right, b0 → C |
| `LSRB` |  |  |  |  | 54 | `-0↕-↕` | B: logical shift right, b0 → C |
| `LSRD`† |  |  |  |  | 1044 | `-0↕-↕` | D: logical shift right, b0 → C |
| `LSRW`† |  |  |  |  | 1054 | `-0↕-↕` | W: logical shift right, b0 → C |
| `MUL` |  |  |  |  | 3D | `--↕-↕` | D ← A × B (unsigned), C ← bit 7 of B |
| `MULD`† | 118F | 119F | 11AF | 11BF |  | `-↕↕00` | Q ← D × M:M+1 (signed) |
| `NEG` |  | 00 | 60 | 70 |  | `?↕↕↕↕` | M ← 0 − M |
| `NEGA` |  |  |  |  | 40 | `?↕↕↕↕` | A ← 0 − A |
| `NEGB` |  |  |  |  | 50 | `?↕↕↕↕` | B ← 0 − B |
| `NEGD`† |  |  |  |  | 1040 | `-↕↕↕↕` | D ← 0 − D |
| `NOP` |  |  |  |  | 12 | `-----` | no operation |
| `OIM`† |  | 01 | 61 | 71 |  | `-↕↕0-` | M ← M OR # |
| `ORA` | 8A | 9A | AA | BA |  | `-↕↕0-` | A ← A OR M |
| `ORB` | CA | DA | EA | FA |  | `-↕↕0-` | B ← B OR M |
| `ORCC` | 1A |  |  |  |  | `CC` | CC ← CC OR # |
| `ORD`† | 108A | 109A | 10AA | 10BA |  | `-↕↕0-` | D ← D OR M:M+1 |
| `ORR`† |  |  |  |  | 1035 r | `-↕↕0-` | r1 ← r1 OR r0 |
| `PSHS` |  |  |  |  | 34 r | `-----` | push registers on S |
| `PSHSW`† |  |  |  |  | 1038 | `-----` | push W on S |
| `PSHU` |  |  |  |  | 36 r | `-----` | push registers on U |
| `PSHUW`† |  |  |  |  | 103A | `-----` | push W on U |
| `PULS` |  |  |  |  | 35 r | `-----` | pull registers from S (CC: flags) |
| `PULSW`† |  |  |  |  | 1039 | `-----` | pull W from S |
| `PULU` |  |  |  |  | 37 r | `-----` | pull registers from U (CC: flags) |
| `PULUW`† |  |  |  |  | 103B | `-----` | pull W from U |
| `ROL` |  | 09 | 69 | 79 |  | `-↕↕↕↕` | M: rotate left through C |
| `ROLA` |  |  |  |  | 49 | `-↕↕↕↕` | A: rotate left through C |
| `ROLB` |  |  |  |  | 59 | `-↕↕↕↕` | B: rotate left through C |
| `ROLD`† |  |  |  |  | 1049 | `-↕↕↕↕` | D: rotate left through C |
| `ROLW`† |  |  |  |  | 1059 | `-↕↕↕↕` | W: rotate left through C |
| `ROR` |  | 06 | 66 | 76 |  | `-↕↕-↕` | M: rotate right through C |
| `RORA` |  |  |  |  | 46 | `-↕↕-↕` | A: rotate right through C |
| `RORB` |  |  |  |  | 56 | `-↕↕-↕` | B: rotate right through C |
| `RORD`† |  |  |  |  | 1046 | `-↕↕-↕` | D: rotate right through C |
| `RORW`† |  |  |  |  | 1056 | `-↕↕-↕` | W: rotate right through C |
| `RTI` |  |  |  |  | 3B | `CC` | pull registers from S (all if E = 1) |
| `RTS` |  |  |  |  | 39 | `-----` | pull PC from S |
| `SBCA` | 82 | 92 | A2 | B2 |  | `?↕↕↕↕` | A ← A − M − C |
| `SBCB` | C2 | D2 | E2 | F2 |  | `?↕↕↕↕` | B ← B − M − C |
| `SBCD`† | 1082 | 1092 | 10A2 | 10B2 |  | `-↕↕↕↕` | D ← D − M:M+1 − C |
| `SBCR`† |  |  |  |  | 1033 r | `-↕↕↕↕` | r1 ← r1 − r0 − C |
| `SEX` |  |  |  |  | 1D | `-↕↕--` | D ← B sign extended |
| `SEXW`† |  |  |  |  | 14 | `-↕↕--` | Q ← W sign extended (D ← $0000/$FFFF) |
| `STA` |  | 97 | A7 | B7 |  | `-↕↕0-` | M ← A |
| `STB` |  | D7 | E7 | F7 |  | `-↕↕0-` | M ← B |
| `STBT`† |  | 1137 |  |  |  | `-----` | M.d ← r.s |
| `STD` |  | DD | ED | FD |  | `-↕↕0-` | M:M+1 ← D |
| `STE`† |  | 1197 | 11A7 | 11B7 |  | `-↕↕0-` | M ← E |
| `STF`† |  | 11D7 | 11E7 | 11F7 |  | `-↕↕0-` | M ← F |
| `STQ`† |  | 10DD | 10ED | 10FD |  | `-↕↕0-` | M:M+3 ← Q ¹ |
| `STS` |  | 10DF | 10EF | 10FF |  | `-↕↕0-` | M:M+1 ← S |
| `STU` |  | DF | EF | FF |  | `-↕↕0-` | M:M+1 ← U |
| `STW`† |  | 1097 | 10A7 | 10B7 |  | `-↕↕0-` | M:M+1 ← W |
| `STX` |  | 9F | AF | BF |  | `-↕↕0-` | M:M+1 ← X |
| `STY` |  | 109F | 10AF | 10BF |  | `-↕↕0-` | M:M+1 ← Y |
| `SUBA` | 80 | 90 | A0 | B0 |  | `?↕↕↕↕` | A ← A − M |
| `SUBB` | C0 | D0 | E0 | F0 |  | `?↕↕↕↕` | B ← B − M |
| `SUBD` | 83 | 93 | A3 | B3 |  | `-↕↕↕↕` | D ← D − M:M+1 |
| `SUBE`† | 1180 | 1190 | 11A0 | 11B0 |  | `?↕↕↕↕` | E ← E − M |
| `SUBF`† | 11C0 | 11D0 | 11E0 | 11F0 |  | `?↕↕↕↕` | F ← F − M |
| `SUBR`† |  |  |  |  | 1032 r | `-↕↕↕↕` | r1 ← r1 − r0 |
| `SUBW`† | 1080 | 1090 | 10A0 | 10B0 |  | `-↕↕↕↕` | W ← W − M:M+1 |
| `SWI` |  |  |  |  | 3F | `-----` | push all registers, set I and F, PC ← [$FFFA] |
| `SWI2` |  |  |  |  | 103F | `-----` | push all registers, PC ← [$FFF4] |
| `SWI3` |  |  |  |  | 113F | `-----` | push all registers, PC ← [$FFF2] |
| `SYNC` |  |  |  |  | 13 | `-----` | wait for interrupt |
| `TFM`† |  |  |  |  | 1138–113B r | `-----` | block move of W bytes: r0+,r1+ / r0−,r1− / r0+,r1 / r0,r1+ |
| `TFR` |  |  |  |  | 1F r | `-----` | copy register r0 → r1 (CC as target changes flags) |
| `TIM`† |  | 0B | 6B | 7B |  | `-↕↕0-` | M AND # (flags only) |
| `TST` |  | 0D | 6D | 7D |  | `-↕↕0-` | test M (flags only) |
| `TSTA` |  |  |  |  | 4D | `-↕↕0-` | test A (flags only) |
| `TSTB` |  |  |  |  | 5D | `-↕↕0-` | test B (flags only) |
| `TSTD`† |  |  |  |  | 104D | `-↕↕0-` | test D (flags only) |
| `TSTE`† |  |  |  |  | 114D | `-↕↕0-` | test E (flags only) |
| `TSTF`† |  |  |  |  | 115D | `-↕↕0-` | test F (flags only) |
| `TSTW`† |  |  |  |  | 105D | `-↕↕0-` | test W (flags only) |

¹ The Specht source notes a CPU bug: `LDQ`/`STQ` set N and Z according to
D instead of the whole Q.

² Division by zero raises an exception: MD bit 7 is set and execution
continues at the vector `$FFF0` (as for an illegal opcode, then MD bit 6).
If the quotient does not fit into B or W, V is set.

---

## Appendix B: Postbytes

The values in this appendix were produced with BS9 and checked against the
MAME disassembler.

### B.1 Indexed addressing

`RR` selects the index register: `00` = X, `01` = Y, `10` = U, `11` = S.
Bit 4 (`I`) selects the indirect form `[...]`. One or two offset bytes
follow the postbyte where needed.

| Postbyte | Form | Indirect | Extra bytes | Note |
|----------|------|----------|-------------|------|
| `0RRnnnnn` | `n,R` | – | 0 | 5 bit offset −16..15 |
| `1RR00000` | `,R+` | – | 0 | |
| `1RRI0001` | `,R++` | `[,R++]` | 0 | |
| `1RR00010` | `,-R` | – | 0 | |
| `1RRI0011` | `,--R` | `[,--R]` | 0 | |
| `1RRI0100` | `,R` | `[,R]` | 0 | |
| `1RRI0101` | `B,R` | `[B,R]` | 0 | |
| `1RRI0110` | `A,R` | `[A,R]` | 0 | |
| `1RRI0111` | `E,R` | `[E,R]` | 0 | 6309 |
| `1RRI1000` | `n,R` | `[n,R]` | 1 | 8 bit offset |
| `1RRI1001` | `n,R` | `[n,R]` | 2 | 16 bit offset |
| `1RRI1010` | `F,R` | `[F,R]` | 0 | 6309 |
| `1RRI1011` | `D,R` | `[D,R]` | 0 | |
| `1xxI1100` | `n,PCR` | `[n,PCR]` | 1 | 8 bit offset, any RR (BS9: 00) |
| `1xxI1101` | `n,PCR` | `[n,PCR]` | 2 | 16 bit offset |
| `1RRI1110` | `W,R` | `[W,R]` | 0 | 6309 |
| `10011111` | – | `[n]` | 2 | extended indirect |

Forms with the W register (6309 only), using codes that are invalid on
the 6809:

| Postbyte | Form | Postbyte | Indirect | Extra bytes |
|----------|------|----------|----------|-------------|
| `$8F` | `,W` | `$90` | `[,W]` | 0 |
| `$AF` | `n,W` | `$B0` | `[n,W]` | 2 (always 16 bit) |
| `$CF` | `,W++` | `$D0` | `[,W++]` | 0 |
| `$EF` | `,--W` | `$F0` | `[,--W]` | 0 |

Examples: `LDA ,X+` = `A6 80`, `LDA [B,S]` = `A6 F5`, `LDA -16,X` =
`A6 10`, `LDA [$1234]` = `A6 9F 12 34`.

### B.2 Register codes (TFR, EXG, ADDR … CMPR)

Postbyte: high nibble = first register (`r0`), low nibble = second
register (`r1`). Example: `TFR D,X` = `1F 01`, `ADDR W,D` = `10 30 60`.

| Code | Register | Code | Register |
|------|----------|------|----------|
| `0` | D | `8` | A |
| `1` | X | `9` | B |
| `2` | Y | `A` | CC |
| `3` | U | `B` | DP |
| `4` | S | `C` | 0 (6309) |
| `5` | PC | `D` | 0 (6309, BS9 uses D) |
| `6` | W (6309) | `E` | E (6309) |
| `7` | V (6309) | `F` | F (6309) |

### B.3 PSHS, PULS, PSHU, PULU

Each postbyte bit selects one register. Registers are pushed from bit 7
to bit 0 and pulled in the opposite order, so after a push CC is at the
lowest address.

| Bit | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
|-----|---|---|---|---|---|---|---|---|
| Register | PC | U or S | Y | X | DP | B | A | CC |

Bit 6 is U for `PSHS`/`PULS` and S for `PSHU`/`PULU`. W is pushed with the
separate instructions `PSHSW`, `PULSW`, `PSHUW`, `PULUW`.
Example: `PSHS PC,U,Y,X,DP,B,A,CC` = `34 FF`, `PULU S` = `37 40`.

### B.4 TFM

Postbyte: high nibble = source (`r0`), low nibble = destination (`r1`),
using the codes 0–4 from B.2 (D, X, Y, U, S). W holds the byte count.

| Opcode | Form | Source | Destination |
|--------|------|--------|-------------|
| `$1138` | `TFM r0+,r1+` | increment | increment |
| `$1139` | `TFM r0-,r1-` | decrement | decrement |
| `$113A` | `TFM r0+,r1` | increment | fixed |
| `$113B` | `TFM r0,r1+` | fixed | increment |

Example: `TFM X+,Y+` = `11 38 12`.

### B.5 Bit instructions (BAND … STBT)

```
Bit:    7  6 | 5  4  3 | 2  1  0
         R R |  S S S  |  D D D
```

| Field | Meaning |
|-------|---------|
| `RR` | register: `00` = CC, `01` = A, `10` = B, `11` invalid |
| `SSS` | source bit: memory bit, for `STBT` the register bit |
| `DDD` | destination bit: register bit, for `STBT` the memory bit |

The postbyte is followed by the low byte of the direct page address.
Example: `LDBT A,5,1,$40` = `LDBT A.1,$40.5` = `11 36 69 40`.

### B.6 MD register (LDMD, BITMD)

| Bit | Write (`LDMD`) | Read (`BITMD`) |
|-----|----------------|----------------|
| 0 | 1 = native mode | – |
| 1 | 1 = FIRQ saves all registers like IRQ | – |
| 6 | – | 1 = illegal opcode |
| 7 | – | 1 = division by zero |

`BITMD` tests only bits 6 and 7 and clears the bits tested.
