/*

*******************
Bit Shift Assembler
*******************

The assembler was developed and tested on a MAC with macOS Catalina.
Using no specific options of the host system, it should run on any
computer with a standard C-compiler, e.g. Linux, Windows, Amiga OS, etc.

This assembler is a Cross-Assembler, it is run on a (modern) host system,
but produces code for target machines running a Motorola 6809
or a Hitachi 6309 CPU, e.g. Thomson MO and TO series,
Dragon 32/64, Commodore Super PET and Tandy CoCo.


Compiling
=========
If your compiler is named "gcc" for example, compile with:

gcc -o bs9 bs9.c

If you have GNU make and sudo installed, you may also use these lines
to install the binary to /usr/local/bin:

make
sudo make install

Running
=======
If you have a source code named "hello.as9", run the assembler with:

bs9 hello

It will read "hello.as9" as input file and write the
listing file with cross reference "hello.ls9".
Binary output is controlled within the source file by means
of the pseudo op "STORE" (see below for syntax):

Case sensitivity
================
mnemonics, and pseudo opcodes are insensitive to case:

LDA lda Lda are all equivalent (Load Accumulator A)

FCB fcb Fcb are all equivalent (define byte data)

Label and named constants are case sensitive by default!
The option "-i" switches off the case sensitivity for symbols.
Also the pseudo op "CASE +/-" may be used to switch sensitivity.

LDA #Cr  and LDA #CR  use different constants!
JMP Lab_10 and JMP LAB_10  jump to different targets!

Directives
==========
CPU = 6809                     allow code for 6809 only
CPU = 6309                     allow full 6309 instruction set (default)

Labels must start with a alphabetic ASCII character (A-Z, a-u) or
a dot (.) or an underline (_). Starting with dot or underline declares
local variables which are used in the current scope (module or subroutine).
Labels, that begin with an alphabetic character are considered global
and must be defined only once in the source code.
Labels need not to start at the beginning of a line, they may start
after an indentation. This has the side effect, that mistyped mnemonics
may be interpreted as labels without error messages. Therefore the
usage of a source code editor with syntax highlighting for the
6809 and 6309 mnemonics is recommended. A syntax file for the vim
editor is included in the BS9 repository.
Also check after assembly the list of symbols for defined but unused
symbols.

Labels and Constants
====================

LABEL   LDX  #Value            define LABEL for current PC
TXTPTR  = $21b8                define constant TXTPTR
OLDPTR  EQU $21ba              define constant OLDPTR
CURRENT SET 5                  define variable CURRENT

Modules (Subroutines)
=====================

The pseudo instructions

MODULE
...
ENDMOD

or the aliases

SUBROUTINE
...
ENDSUB

define a namespace for local variables.
Variables starting with a '.' (dot) have a scope limited to code
between MODULE and ENDMOD.
Example:

MODULE Delay
.loop  LEAX -1,X
       BNE  .loop
       RTS
ENDMOD

MODULE Strout
.loop  LDA  ,X+
       BEQ  .ret
       JSR  Chrout
       BRA  .loop
.ret   RTS
ENDMOD

There is no conflict in using the label ".loop" twice, because they
are used in separate modules. Internally the assembler generates the names:

Delay.loop
Strout.loop
Strout.ret

for these labels.

Local variables are accessible from the outside by preceding them with
the module or subroutine name, as shown in the example above.

Assign addresses to symbols
===========================
LABEL   ENUM value             define label with value
LABEL   ENUM                   use last ENUM value + 1

& = value                      set start value for BSS segment
TXTPTR  BSS 2                  assign TXTPTR = &, & += 2
CURSOR  BSS 1                  assign CURSOR = &, & += 1

Labels and constants can have only one value.
Variables, which get their value assigned with "SET",
may change their values.
Labels that are defined by their current position must start
at the first column.

Examples of pseudo opcodes (directives):
========================================
ORG  $E000                     set program counter
STORE START,$2000,"basic.rom" write binary image file "basic.rom"
STORE START,$2000,"basic.rom",bin,1 write binary image, headed by load address
STORE START,$2000,"basic.s19",s19 write binary file in Motorola S-Record format
STORE START,$2000,"basic.s19",s19,Main write binary and provide execution start address
LOAD  START,"image.bin"        load binary file to START and following addresses
LOAD  "image.bin"              load binary file starting at current address
LIST +                         switch on  assembler listing
LIST -                         switch off assembler listing
BITS . . * . * . . .           stores a byte from 8 bit symbols
BYTE $20,"Example",0           stores a series of mixed data
                               (values > 255 or < -128 as 16 bit word)
WORD LAB_10, WriteTape,$0200   stores a series of word data
LONG 1000000                   stores 32 bit long data
REAL  3.1415926                stores a 32 bit real
FILL  N ($EA)                  fill memory with N bytes containing $EA
FILL  $A000 - * (0)            fill memory from pc(*) upto $9FFF
INCLUDE "filename"             includes specified file
END                            stops assembly
CASE -                         symbols are not case sensitive
SIZE                           print code size info
TXTTAB BSS 2                   define TXTTAB and increase address pointer by 2
  * = $E000                    set program counter
  & = $033A                    set BSS address pointer
ORG   $E000                    set program counter
SETDP $20                      assume content of direct page register
FCB   $20,"Example",0          stores bytes and strings
                               (each value one byte: -128..255)
FDB   LAB_10, WriteTape,$0200  stores a series of word data
FCC   "Example\n"              store ASCII string
ALIGN 16                       align PC (fill gaps with NOPs)
ALIGN * 8 (0)                  align PC (fill gaps with 0)
ALIGN & 256 (0)                align BSS (fill gaps with 0)

Examples of Operands
====================
    6      = decimal constant
 $A12      = hex constant
MURX       = label or constant
"hello\r"  = ASCII string with CR at end
Table_Offset + 2 * [LEN-1] = address

Constants
=========
'A'         char constant
%1111 0000  bytet constant
?           length of BYTE data line
$ffd2       hex constant

Unary  operators in address calculations
========================================
<    force direct page / 8 bit mode (it does NOT select the low byte)
>    force extended / 16 bit mode (override DP mode)
(    parenthesis
)    parenthesis
+    positive sign
-    negative sign
!    logical NOT
~    bitwise NOT

Binary operators in address calculations
========================================
+     addition
-     subtraction
*     multiplication or program counter (context sensitive)
/     division
&     bitwise and
|     bitwise or
^     bitwise xor

Relational operators
====================
==    equal
!=    not equal
>     greater than
<     less than
>=    greater than or equal to
<=    less than or equal to
<<    left shift
>>    right shift
&&    and
||    or

Relational operators return the integer 0 (false) or 1 (true).

User macros
===========
Example:

MACRO PrintString(Message)
   LDX   #Message    ; address of message
   LDB   #?Message   ; length of message
   JMP   [SWI1PT]    ; jump through vector
ENDM

defines a MACRO for loading a 16bit word into X and Y

Call:

OK     .BYTE "\nOK\n"

PrintString(OK)

Generated Code:

   LDX #OK
   LDB #4
   JMP   [SWI1PT]

Macros cannot be used recursively!  They must not call itself in its body.
A macro declaration cannot include another macro declaration in its body.
Macro names must not match reserved words like mnemonnics or instructions.
Arguments may contain balanced parentheses, quoted strings and commas inside them.

Macros accept up to 10 parameter and may have any length.
The macro call replaces all occurences of the dummy parameter in the
definition with the actual parameter if following conditions are fulfilled:
The text to be replaced is a word delimited by characters that are not from
(A-Z,a-z,0-9,_,.,$) which are allowed in identifiers.
Example:

MACRO LDBOTH (A,B)
  LDA #A
  LDB #B
ENDM

called as

LDBOTH(3,4)

expands to

   LDA #3
   LDB #4

Notice, that the 'A' in LDA and 'B' in LDB is unaffected.

The replacement replaces matching text in strings and comments too!

MACLIST ON  : List expanded macro code lines
MACLIST OFF : Do not list expanded macro code lines

Conditional assembly
====================
Example: Assemble first part if C64 has a non zero value

if MO5
   STA $D000
else
   STA $9000
endif

Example: Assemble first part if MO5 is defined ($0000 - $ffff)
(undefined symbols are set to UNDEF ($5a5aa5a5)

ifdef MO5
   STA $D000
else
   STA $9000
endif

assembles the first statement if MO5 is not zero and the second if zero.

Example: Assemble if symbol is undefined

ifndef TO9
   STA $D000 ; Code for MO5 and TO8
endif

Another example:

if MO5 | TO9          ; true if either MO5 or TO9 is true (not zero)
   LDA #MASK
if MO5
   STA ICR_REG
else
   STA TO9_ICR_REG
endif                   ; finishes inner if
endif                   ; finishes outer if

Example: check and force error

if (MAXLEN & $ff00)
   #error This code is 8 bit only, MAXLEN too large!
endif

The maximum nesting depth is 10

For more examples see the complete operating system for the
Thomson MO5 available from the user "Bit Shifter" e.g. at
forum64 or the forum of the VzEkC.

Listing
=======

The program listings lists the original source code preceded by the
generated code in form of hexadecimal bigendian word or byte values.
For example:

  27 9ff6   b6    fe30         LDA     IO_SDCARD
  28 9ff9 1034 8e              ANDR    A,E       ; test IO_INCD#
  29 9ffc   27      06         BEQ     +
  30 9ffe   8e    a096         LDX     #Msg_NOT  ; " not"
  ^  ^    ^    ^  ^            ^       ^         ^
  |  |    |    |  |            |       |         \- Comment
  |  |    |    |  |            |       \----------- Operand
  |  |    |    |  |            \------------------- Mnemonic
  |  |    |    |  \----- Address/Value Operand (Word or Byte)
  |  |    |    \-------- Postbyte (Byte)
  |  |    \------------- Opcode (Word or Byte)
  |  \------------------ Program address
  \--------------------- Line number
*/

// switch off windows warnings for string functions

#define _CRT_SECURE_NO_WARNINGS


// Define M_PI

// #define _XOPEN_SOURCE 500

#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <time.h>
#include <math.h>

#ifndef M_PI
    #define M_PI 3.14159265358979323846
#endif

typedef unsigned int UINT;
#define BYTEMIN (-128)
#define BYTEMAX ( 255)
#define WORDMIN (-32768)
#define WORDMAX ( 65535)

int CPU = 6309; // default: Hitachi 6309

#define MAX_STR 1024

// The array ROM receives the assembled code.
// The size is one page more than 64K because program counter
// overflows are detected after using the new value.
// So references to pc + n do no harm if pc is near the boundary

unsigned char ROM[0x10100]; // binary

int ErrNum;          // error count
int ListGlobal = 1;  // global listing control
int ListOn = 1;      // listing control

FILE *sf; // source       file
FILE *lf; // listing      file
FILE *df; // debug        file
FILE *pf; // preprocessed file
FILE *of; // object       file
FILE *yf; // symbols      file

// forward references

void AddLabel(char *p);
void ErrorLine(char *p);
void ErrorMsg(const char *format, ...);
void ErrorExit(const char *msg, char *ptr);
void CheckReserved(int v, char *p);
char *ExtractOpText(char *);
char *EvalOperand(char *, int *, int);
char *ExtractValue(char *, int *);
void OperandError(char *);
#define ML 256
char Line[ML+ML];            // source line

// *******
// GetLine
// *******

void GetLine(FILE *f)
{
   char *e;     // error condition or EOF
   size_t l;    // string length
   Line[0] = 0; // empty line
   e = fgets(Line,sizeof(Line),f);
   if (e != Line && !feof(f)) ErrorExit("Read error\n",NULL);
   l = strlen(Line);
   if (l && Line[l-1] == 10) Line[--l] = 0; // Remove linefeed
   if (l && Line[l-1] == 13) Line[--l] = 0; // Remove return
   if (l >= ML) ErrorExit("Line too long\n",Line);
   if (l && feof(f)) clearerr(f);
}

// store code or data into ROM array

// *******
// PutByte
// *******

void PutByte(int i, int v)
{
   ROM[i] = v & 0xff;
}

// *******
// PutWord
// *******

void PutWord(int i, int v)
{
   ROM[i]   = v >> 8  ;
   ROM[i+1] = v & 0xff;
}

// *********
// SkipSpace
// *********

char *SkipSpace(char *p)
{
   if (*p) while (isspace(*p)) ++p;
   return p;
}

// **********
// StrCaseStr
// **********

char *StrCaseStr(char *s1, const char *s2)
{
   int i,l;
   l = strlen(s2);
   s1 = SkipSpace(s1);
   if ((int)strlen(s1) < l) return NULL;
   for (i=0 ; i < l ; ++i)
      if (toupper(s1[i]) != s2[i]) return NULL;
   if (isspace(s1[l]) || s1[l] == 0 || s1[l] == ';') return s1;
   return NULL;
}

// ***********
// AssertAlloc
// ***********

void *AssertAlloc(void *p)
{
   if (p) return p;
   fprintf(stderr, "Allocation of memory failed.\n");
   exit(1);
}

// ***********
// MallocOrDie
// ***********

void *MallocOrDie(size_t size)
{
   return AssertAlloc(calloc(size,1));
}

// ************
// ReallocOrDie
// ************

void *ReallocOrDie(void *p, size_t size)
{
   return AssertAlloc(realloc(p, size));
}

// ************
// AssertFileOp
// ************

FILE *AssertFileOp(FILE *p, const char *msg)
{
   if (p) return p;
   perror(msg);
   exit(1);
}

// *******
// StrNDup
// *******

char *StrNDup(void *src, unsigned int n)
{
   char *dst;
   if (n > MAX_STR)
   {
      fprintf(stderr,"*** tried to allocate %d bytes for string\n",n);
      fprintf(stderr,"*** current maximum length is %d\n",MAX_STR);
      exit(1);
   }
   dst = (char *)MallocOrDie(n+1);
   memmove(dst,src,n);
   return dst;
 }

#define ADMODES 8

enum Addressing_Mode
{
   AM_None        , // 0
   AM_Inherent    , // 1
   AM_Register    , // 2
   AM_Relative    , // 3
   AM_Immediate   , // 4
   AM_Direct      , // 5
   AM_Indexed     , // 6
   AM_Extended      // 7
};

// Opcodes used in branch & jump optmisation

#define OP_LBRA    0x16
#define OP_LBSR    0x17
#define OP_BRA     0x20
#define OP_BRN     0x21
#define OP_LBRN  0x1021
#define OP_BHI     0x22
#define OP_LBHI  0x1022
#define OP_BLE     0x2F
#define OP_LBLE  0x102F
#define OP_JMP_E   0x7E
#define OP_BSR     0x8D
#define OP_JSR_E   0xBD

struct MatStruct
{
   char Mne[6];       // Mnemonic
   int  Opc[ADMODES]; // Opcodes
} Mat[] =
{
//             0       1      2      3      4      5      6      7
//   Mnem    CPU   Inher    Reg   Rela    Imm Direct    Ind    Ext
// ---------------------------------------------------------------
   {"NEG"     ,{0,    -1,    -1,    -1,    -1,  0x00,  0x60,  0x70}},
   {"COM"     ,{0,    -1,    -1,    -1,    -1,  0x03,  0x63,  0x73}},
   {"LSR"     ,{0,    -1,    -1,    -1,    -1,  0x04,  0x64,  0x74}},
   {"ROR"     ,{0,    -1,    -1,    -1,    -1,  0x06,  0x66,  0x76}},
   {"ASR"     ,{0,    -1,    -1,    -1,    -1,  0x07,  0x67,  0x77}},
   {"ASL"     ,{0,    -1,    -1,    -1,    -1,  0x08,  0x68,  0x78}},
   {"LSL"     ,{0,    -1,    -1,    -1,    -1,  0x08,  0x68,  0x78}},
   {"ROL"     ,{0,    -1,    -1,    -1,    -1,  0x09,  0x69,  0x79}},
   {"DEC"     ,{0,    -1,    -1,    -1,    -1,  0x0a,  0x6a,  0x7a}},
   {"INC"     ,{0,    -1,    -1,    -1,    -1,  0x0c,  0x6c,  0x7c}},
   {"TST"     ,{0,    -1,    -1,    -1,    -1,  0x0d,  0x6d,  0x7d}},
   {"JMP"     ,{0,    -1,    -1,    -1,    -1,  0x0e,  0x6e,  0x7e}},
   {"CLR"     ,{0,    -1,    -1,    -1,    -1,  0x0f,  0x6f,  0x7f}},
   {"NOP"     ,{0,  0x12,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"SYNC"    ,{0,  0x13,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"LBRA"    ,{0,    -1,    -1,  0x16,    -1,    -1,    -1,    -1}},
   {"LBSR"    ,{0,    -1,    -1,  0x17,    -1,    -1,    -1,    -1}},
   {"DAA"     ,{0,  0x19,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"ORCC"    ,{0,    -1,    -1,    -1,  0x1a,    -1,    -1,    -1}},
   {"ANDCC"   ,{0,    -1,    -1,    -1,  0x1c,    -1,    -1,    -1}},
   {"SEX"     ,{0,  0x1d,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"EXG"     ,{0,    -1,  0x1e,    -1,    -1,    -1,    -1,    -1}},
   {"TFR"     ,{0,    -1,  0x1f,    -1,    -1,    -1,    -1,    -1}},
   {"BRA"     ,{0,    -1,    -1,  0x20,    -1,    -1,    -1,    -1}},
   {"BRN"     ,{0,    -1,    -1,  0x21,    -1,    -1,    -1,    -1}},
   {"BHI"     ,{0,    -1,    -1,  0x22,    -1,    -1,    -1,    -1}},
   {"BLS"     ,{0,    -1,    -1,  0x23,    -1,    -1,    -1,    -1}},
   {"BCC"     ,{0,    -1,    -1,  0x24,    -1,    -1,    -1,    -1}},
   {"BHS"     ,{0,    -1,    -1,  0x24,    -1,    -1,    -1,    -1}},
   {"BCS"     ,{0,    -1,    -1,  0x25,    -1,    -1,    -1,    -1}},
   {"BLO"     ,{0,    -1,    -1,  0x25,    -1,    -1,    -1,    -1}},
   {"BNE"     ,{0,    -1,    -1,  0x26,    -1,    -1,    -1,    -1}},
   {"BEQ"     ,{0,    -1,    -1,  0x27,    -1,    -1,    -1,    -1}},
   {"BVC"     ,{0,    -1,    -1,  0x28,    -1,    -1,    -1,    -1}},
   {"BVS"     ,{0,    -1,    -1,  0x29,    -1,    -1,    -1,    -1}},
   {"BPL"     ,{0,    -1,    -1,  0x2a,    -1,    -1,    -1,    -1}},
   {"BMI"     ,{0,    -1,    -1,  0x2b,    -1,    -1,    -1,    -1}},
   {"BGE"     ,{0,    -1,    -1,  0x2c,    -1,    -1,    -1,    -1}},
   {"BLT"     ,{0,    -1,    -1,  0x2d,    -1,    -1,    -1,    -1}},
   {"BGT"     ,{0,    -1,    -1,  0x2e,    -1,    -1,    -1,    -1}},
   {"BLE"     ,{0,    -1,    -1,  0x2f,    -1,    -1,    -1,    -1}},
   {"LEAX"    ,{0,    -1,    -1,    -1,    -1,    -1,  0x30,    -1}},
   {"LEAY"    ,{0,    -1,    -1,    -1,    -1,    -1,  0x31,    -1}},
   {"LEAS"    ,{0,    -1,    -1,    -1,    -1,    -1,  0x32,    -1}},
   {"LEAU"    ,{0,    -1,    -1,    -1,    -1,    -1,  0x33,    -1}},
   {"PSHS"    ,{0,    -1,  0x34,    -1,    -1,    -1,    -1,    -1}},
   {"PULS"    ,{0,    -1,  0x35,    -1,    -1,    -1,    -1,    -1}},
   {"PSHU"    ,{0,    -1,  0x36,    -1,    -1,    -1,    -1,    -1}},
   {"PULU"    ,{0,    -1,  0x37,    -1,    -1,    -1,    -1,    -1}},
   {"RTS"     ,{0,  0x39,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"ABX"     ,{0,  0x3a,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"RTI"     ,{0,  0x3b,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"CWAI"    ,{0,    -1,    -1,    -1,  0x3c,    -1,    -1,    -1}},
   {"MUL"     ,{0,  0x3d,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"SWI"     ,{0,  0x3f,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"NEGA"    ,{0,  0x40,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"COMA"    ,{0,  0x43,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"LSRA"    ,{0,  0x44,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"RORA"    ,{0,  0x46,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"ASRA"    ,{0,  0x47,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"ASLA"    ,{0,  0x48,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"LSLA"    ,{0,  0x48,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"ROLA"    ,{0,  0x49,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"DECA"    ,{0,  0x4a,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"INCA"    ,{0,  0x4c,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"TSTA"    ,{0,  0x4d,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"CLRA"    ,{0,  0x4f,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"NEGB"    ,{0,  0x50,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"COMB"    ,{0,  0x53,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"LSRB"    ,{0,  0x54,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"RORB"    ,{0,  0x56,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"ASRB"    ,{0,  0x57,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"ASLB"    ,{0,  0x58,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"LSLB"    ,{0,  0x58,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"ROLB"    ,{0,  0x59,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"DECB"    ,{0,  0x5a,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"INCB"    ,{0,  0x5c,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"TSTB"    ,{0,  0x5d,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"CLRB"    ,{0,  0x5f,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"SUBA"    ,{0,    -1,    -1,    -1,  0x80,  0x90,  0xa0,  0xb0}},
   {"CMPA"    ,{0,    -1,    -1,    -1,  0x81,  0x91,  0xa1,  0xb1}},
   {"SBCA"    ,{0,    -1,    -1,    -1,  0x82,  0x92,  0xa2,  0xb2}},
   {"SUBD"    ,{0,    -1,    -1,    -1,  0x83,  0x93,  0xa3,  0xb3}},
   {"ANDA"    ,{0,    -1,    -1,    -1,  0x84,  0x94,  0xa4,  0xb4}},
   {"BITA"    ,{0,    -1,    -1,    -1,  0x85,  0x95,  0xa5,  0xb5}},
   {"LDA"     ,{0,    -1,    -1,    -1,  0x86,  0x96,  0xa6,  0xb6}},
   {"EORA"    ,{0,    -1,    -1,    -1,  0x88,  0x98,  0xa8,  0xb8}},
   {"ADCA"    ,{0,    -1,    -1,    -1,  0x89,  0x99,  0xa9,  0xb9}},
   {"ORA"     ,{0,    -1,    -1,    -1,  0x8a,  0x9a,  0xaa,  0xba}},
   {"ADDA"    ,{0,    -1,    -1,    -1,  0x8b,  0x9b,  0xab,  0xbb}},
   {"CMPX"    ,{0,    -1,    -1,    -1,  0x8c,  0x9c,  0xac,  0xbc}},
   {"BSR"     ,{0,    -1,    -1,  0x8d,    -1,    -1,    -1,    -1}},
   {"LDX"     ,{0,    -1,    -1,    -1,  0x8e,  0x9e,  0xae,  0xbe}},
   {"STA"     ,{0,    -1,    -1,    -1,    -1,  0x97,  0xa7,  0xb7}},
   {"JSR"     ,{0,    -1,    -1,    -1,    -1,  0x9d,  0xad,  0xbd}},
   {"STX"     ,{0,    -1,    -1,    -1,    -1,  0x9f,  0xaf,  0xbf}},
   {"SUBB"    ,{0,    -1,    -1,    -1,  0xc0,  0xd0,  0xe0,  0xf0}},
   {"CMPB"    ,{0,    -1,    -1,    -1,  0xc1,  0xd1,  0xe1,  0xf1}},
   {"SBCB"    ,{0,    -1,    -1,    -1,  0xc2,  0xd2,  0xe2,  0xf2}},
   {"ADDD"    ,{0,    -1,    -1,    -1,  0xc3,  0xd3,  0xe3,  0xf3}},
   {"ANDB"    ,{0,    -1,    -1,    -1,  0xc4,  0xd4,  0xe4,  0xf4}},
   {"BITB"    ,{0,    -1,    -1,    -1,  0xc5,  0xd5,  0xe5,  0xf5}},
   {"LDB"     ,{0,    -1,    -1,    -1,  0xc6,  0xd6,  0xe6,  0xf6}},
   {"EORB"    ,{0,    -1,    -1,    -1,  0xc8,  0xd8,  0xe8,  0xf8}},
   {"ADCB"    ,{0,    -1,    -1,    -1,  0xc9,  0xd9,  0xe9,  0xf9}},
   {"ORB"     ,{0,    -1,    -1,    -1,  0xca,  0xda,  0xea,  0xfa}},
   {"ADDB"    ,{0,    -1,    -1,    -1,  0xcb,  0xdb,  0xeb,  0xfb}},
   {"LDD"     ,{0,    -1,    -1,    -1,  0xcc,  0xdc,  0xec,  0xfc}},
   {"LDU"     ,{0,    -1,    -1,    -1,  0xce,  0xde,  0xee,  0xfe}},
   {"STB"     ,{0,    -1,    -1,    -1,    -1,  0xd7,  0xe7,  0xf7}},
   {"STD"     ,{0,    -1,    -1,    -1,    -1,  0xdd,  0xed,  0xfd}},
   {"STU"     ,{0,    -1,    -1,    -1,    -1,  0xdf,  0xef,  0xff}},
   {"LBRN"    ,{0,    -1,    -1,0x1021,    -1,    -1,    -1,    -1}},
   {"LBHI"    ,{0,    -1,    -1,0x1022,    -1,    -1,    -1,    -1}},
   {"LBLS"    ,{0,    -1,    -1,0x1023,    -1,    -1,    -1,    -1}},
   {"LBCC"    ,{0,    -1,    -1,0x1024,    -1,    -1,    -1,    -1}},
   {"LBHS"    ,{0,    -1,    -1,0x1024,    -1,    -1,    -1,    -1}},
   {"LBCS"    ,{0,    -1,    -1,0x1025,    -1,    -1,    -1,    -1}},
   {"LBLO"    ,{0,    -1,    -1,0x1025,    -1,    -1,    -1,    -1}},
   {"LBNE"    ,{0,    -1,    -1,0x1026,    -1,    -1,    -1,    -1}},
   {"LBEQ"    ,{0,    -1,    -1,0x1027,    -1,    -1,    -1,    -1}},
   {"LBVC"    ,{0,    -1,    -1,0x1028,    -1,    -1,    -1,    -1}},
   {"LBVS"    ,{0,    -1,    -1,0x1029,    -1,    -1,    -1,    -1}},
   {"LBPL"    ,{0,    -1,    -1,0x102a,    -1,    -1,    -1,    -1}},
   {"LBMI"    ,{0,    -1,    -1,0x102b,    -1,    -1,    -1,    -1}},
   {"LBGE"    ,{0,    -1,    -1,0x102c,    -1,    -1,    -1,    -1}},
   {"LBLT"    ,{0,    -1,    -1,0x102d,    -1,    -1,    -1,    -1}},
   {"LBGT"    ,{0,    -1,    -1,0x102e,    -1,    -1,    -1,    -1}},
   {"LBLE"    ,{0,    -1,    -1,0x102f,    -1,    -1,    -1,    -1}},
   {"SWI2"    ,{0,0x103f,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"CMPD"    ,{0,    -1,    -1,    -1,0x1083,0x1093,0x10a3,0x10b3}},
   {"CMPY"    ,{0,    -1,    -1,    -1,0x108c,0x109c,0x10ac,0x10bc}},
   {"LDY"     ,{0,    -1,    -1,    -1,0x108e,0x109e,0x10ae,0x10be}},
   {"STY"     ,{0,    -1,    -1,    -1,    -1,0x109f,0x10af,0x10bf}},
   {"LDS"     ,{0,    -1,    -1,    -1,0x10ce,0x10de,0x10ee,0x10fe}},
   {"STS"     ,{0,    -1,    -1,    -1,    -1,0x10df,0x10ef,0x10ff}},
   {"SWI3"    ,{0,0x113f,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"CMPU"    ,{0,    -1,    -1,    -1,0x1183,0x1193,0x11a3,0x11b3}},
   {"CMPS"    ,{0,    -1,    -1,    -1,0x118c,0x119c,0x11ac,0x11bc}},

//   6309      0       1      2      3      4      5      6      7
//   Mnem    CPU   Inher    Reg   Rela    Imm Direct    Ind    Ext
// ---------------------------------------------------------------
   {"SEXW"    ,{1,  0x14,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"ADDR"    ,{1,    -1,0x1030,    -1,    -1,    -1,    -1,    -1}},
   {"ADCR"    ,{1,    -1,0x1031,    -1,    -1,    -1,    -1,    -1}},
   {"SUBR"    ,{1,    -1,0x1032,    -1,    -1,    -1,    -1,    -1}},
   {"SBCR"    ,{1,    -1,0x1033,    -1,    -1,    -1,    -1,    -1}},
   {"ANDR"    ,{1,    -1,0x1034,    -1,    -1,    -1,    -1,    -1}},
   {"ORR"     ,{1,    -1,0x1035,    -1,    -1,    -1,    -1,    -1}},
   {"EORR"    ,{1,    -1,0x1036,    -1,    -1,    -1,    -1,    -1}},
   {"CMPR"    ,{1,    -1,0x1037,    -1,    -1,    -1,    -1,    -1}},
   {"TFM"     ,{1,    -1,0x1138,    -1,    -1,    -1,    -1,    -1}},
   {"BITMD"   ,{1,    -1,    -1,    -1,0x113c,    -1,    -1,    -1}},
   {"LDMD"    ,{1,    -1,    -1,    -1,0x113d,    -1,    -1,    -1}},
   {"PSHSW"   ,{1,0x1038,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"PULSW"   ,{1,0x1039,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"PSHUW"   ,{1,0x103A,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"PULUW"   ,{1,0x103B,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"NEGD"    ,{1,0x1040,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"COMD"    ,{1,0x1043,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"LSRD"    ,{1,0x1044,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"RORD"    ,{1,0x1046,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"ASRD"    ,{1,0x1047,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"ASLD"    ,{1,0x1048,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"LSLD"    ,{1,0x1048,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"ROLD"    ,{1,0x1049,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"DECD"    ,{1,0x104A,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"INCD"    ,{1,0x104C,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"TSTD"    ,{1,0x104D,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"CLRD"    ,{1,0x104F,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"COMW"    ,{1,0x1053,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"LSRW"    ,{1,0x1054,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"RORW"    ,{1,0x1056,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"ROLW"    ,{1,0x1059,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"DECW"    ,{1,0x105A,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"INCW"    ,{1,0x105C,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"TSTW"    ,{1,0x105D,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"CLRW"    ,{1,0x105F,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"COME"    ,{1,0x1143,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"DECE"    ,{1,0x114A,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"INCE"    ,{1,0x114C,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"TSTE"    ,{1,0x114D,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"CLRE"    ,{1,0x114F,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"COMF"    ,{1,0x1153,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"DECF"    ,{1,0x115A,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"INCF"    ,{1,0x115C,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"TSTF"    ,{1,0x115D,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"CLRF"    ,{1,0x115F,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"OIM"     ,{1,    -1,    -1,    -1,    -1,  0x01,  0x61,  0x71}},
   {"AIM"     ,{1,    -1,    -1,    -1,    -1,  0x02,  0x62,  0x72}},
   {"EIM"     ,{1,    -1,    -1,    -1,    -1,  0x05,  0x65,  0x75}},
   {"TIM"     ,{1,    -1,    -1,    -1,    -1,  0x0b,  0x6b,  0x7b}},
   {"STW"     ,{1,    -1,    -1,    -1,    -1,0x1097,0x10a7,0x10b7}},
   {"STQ"     ,{1,    -1,    -1,    -1,    -1,0x10dd,0x10ed,0x10fd}},
   {"STE"     ,{1,    -1,    -1,    -1,    -1,0x1197,0x11a7,0x11b7}},
   {"STF"     ,{1,    -1,    -1,    -1,    -1,0x11d7,0x11e7,0x11f7}},
   {"LDQ"     ,{1,    -1,    -1,    -1,  0xcd,0x10dc,0x10ec,0x10fc}},
   {"SUBW"    ,{1,    -1,    -1,    -1,0x1080,0x1090,0x10a0,0x10b0}},
   {"CMPW"    ,{1,    -1,    -1,    -1,0x1081,0x1091,0x10a1,0x10b1}},
   {"SBCD"    ,{1,    -1,    -1,    -1,0x1082,0x1092,0x10a2,0x10b2}},
   {"ANDD"    ,{1,    -1,    -1,    -1,0x1084,0x1094,0x10a4,0x10b4}},
   {"BITD"    ,{1,    -1,    -1,    -1,0x1085,0x1095,0x10a5,0x10b5}},
   {"LDW"     ,{1,    -1,    -1,    -1,0x1086,0x1096,0x10a6,0x10b6}},
   {"EORD"    ,{1,    -1,    -1,    -1,0x1088,0x1098,0x10a8,0x10b8}},
   {"ADCD"    ,{1,    -1,    -1,    -1,0x1089,0x1099,0x10a9,0x10b9}},
   {"ORD"     ,{1,    -1,    -1,    -1,0x108a,0x109a,0x10aa,0x10ba}},
   {"ADDW"    ,{1,    -1,    -1,    -1,0x108b,0x109b,0x10ab,0x10bb}},
   {"SUBE"    ,{1,    -1,    -1,    -1,0x1180,0x1190,0x11a0,0x11b0}},
   {"CMPE"    ,{1,    -1,    -1,    -1,0x1181,0x1191,0x11a1,0x11b1}},
   {"LDE"     ,{1,    -1,    -1,    -1,0x1186,0x1196,0x11a6,0x11b6}},
   {"ADDE"    ,{1,    -1,    -1,    -1,0x118b,0x119b,0x11ab,0x11bb}},
   {"DIVD"    ,{1,    -1,    -1,    -1,0x118d,0x119d,0x11ad,0x11bd}},
   {"DIVQ"    ,{1,    -1,    -1,    -1,0x118e,0x119e,0x11ae,0x11be}},
   {"MULD"    ,{1,    -1,    -1,    -1,0x118f,0x119f,0x11af,0x11bf}},
   {"SUBF"    ,{1,    -1,    -1,    -1,0x11c0,0x11d0,0x11e0,0x11f0}},
   {"CMPF"    ,{1,    -1,    -1,    -1,0x11c1,0x11d1,0x11e1,0x11f1}},
   {"LDF"     ,{1,    -1,    -1,    -1,0x11c6,0x11d6,0x11e6,0x11f6}},
   {"ADDF"    ,{1,    -1,    -1,    -1,0x11cb,0x11db,0x11eb,0x11fb}},
   {"BAND"    ,{1,    -1,    -1,    -1,    -1,0x1130,    -1,    -1}},
   {"BIAND"   ,{1,    -1,    -1,    -1,    -1,0x1131,    -1,    -1}},
   {"BOR"     ,{1,    -1,    -1,    -1,    -1,0x1132,    -1,    -1}},
   {"BIOR"    ,{1,    -1,    -1,    -1,    -1,0x1133,    -1,    -1}},
   {"BEOR"    ,{1,    -1,    -1,    -1,    -1,0x1134,    -1,    -1}},
   {"BIEOR"   ,{1,    -1,    -1,    -1,    -1,0x1135,    -1,    -1}},
   {"LDBT"    ,{1,    -1,    -1,    -1,    -1,0x1136,    -1,    -1}},
   {"STBT"    ,{1,    -1,    -1,    -1,    -1,0x1137,    -1,    -1}},

//   6309      0       1      2      3      4      5      6      7
//   Mnem    CPU   Inher    Reg   Rela    Imm Direct    Ind    Ext
// ---------------------------------------------------------------
   {"CLRX"    ,{2,0x1200,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"CLRY"    ,{2,0x1201,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"DECX"    ,{2,0x301F,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"DECY"    ,{2,0x313F,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"INCX"    ,{2,0x3001,    -1,    -1,    -1,    -1,    -1,    -1}},
   {"INCY"    ,{2,0x3121,    -1,    -1,    -1,    -1,    -1,    -1}}
 };

#define DIMOP_6809 139
#define DIMOP_6309 (sizeof(Mat) / sizeof(struct MatStruct))

int DimOp = DIMOP_6309;

// register Q is not included, it appears never as operand
// and is only part of the mnemonic

const char *Register_6309[] =
{
//  0   1   2   3   4   5    6   7   8   9    A    B   C   D   E   F
   "D","X","Y","U","S","PC","W","V","A","B","CC","DP","*","0","E","F"
};

const char *Register_6809[] =
{
//  0   1   2   3   4   5    6   7   8   9    A    B   C   D   E   F
   "D","X","Y","U","S","PC","-","-","A","B","CC","DP","*","*","-","-"
};

const char **RegisterNames = Register_6309;

struct PushStruct
{
   char Reg[3];
   int  Val;
} PushList[10] =
{
   {"CC" , 0x01}, // bit 0
   {"A"  , 0x02}, // bit 1
   {"B"  , 0x04}, // bit 2
   {"D"  , 0x06}, // bit 1 and 2
   {"DP" , 0x08}, // bit 3
   {"X"  , 0x10}, // bit 4
   {"Y"  , 0x20}, // bit 5
   {"S"  , 0x40}, // bit 6
   {"U"  , 0x40}, // bit 6
   {"PC" , 0x80}  // bit 7
};


#define UNDEF (int) 0x5a5aa5a5   // marker for undefined values
#define MACLEV      10           // maximum macro nesting

int SkipHex    =  0; // switch on with -x
int Debug      =  0; // switch on with -d
int LiNo       =  0; // line number of current file
int WithLiNo   =  0; // print line numbers in listing if set
int TotalLiNo  =  0; // total line number
int Preprocess =  0; // print preprocessed source file <file.pp>
int Quiet      =  0; // switch for quiet mode
int ERRMAX     = 10; // stop assemby after ERRMAX errors
int EnumValue  = -1; // last used ENUM value
int MacLev     =  0; // macro nesting level
int MacList    =  1; // macro listing option
int ModuleStart;     // address of a module
int Optimize   =  1; // branch and jump omtimization
int Symbols    =  1; // write symbols to file
int FormLn;          // lines per page [inactive]
int DP;              // current direct page
int CodeStyle;       // 1: operand has no spaces (old form)
int MneIndex;        // current mnemonic
int ForcedHex  =  0; // used for BHEX pseudo

#define MAXPASS 50
int MaxPass=MAXPASS;
int Pass;            // pass counter (0 = last pass stores code)
int Changes;         // label address changes
int Unresolved;      // pass 1 counter

int oc;              // op code
int pb;              // post byte
int am;              // address mode
int il;              // instruction length
int ol;              // opcode length
int pl;              // postbyte length
int ql;              // operand length
int pc = -1;         // program counter
int bss = -1;        // bss counter

int IfLevel;         // if nesting level
int Skipping;        // inside 'false' branch
int SkipLine[10];    // skipping value for each nesting level
int ForcedEnd;       // Triggered by END command
int IgnoreCase;      // 1: Ignore case for symbols
int OptIgnoreCase;   // IgnoreCase from command line (-i)
int OptCodeStyle;    // CodeStyle  from command line (-m)
int ForcedMode;      // -1: direct page, +1: extended
int Preset;          // value for initialisation

// Filenames

#define FNSIZE 256

char *Src;           // source file
char  Lst[FNSIZE];   // list file
char  Pre[FNSIZE];   // preprocessed file
char  Sym[FNSIZE];   // symbols
char  Ipa[FNSIZE];   // include path

int GenStart = 0x10000 ; //  Lowest assemble address
int GenEnd   =       0 ; // Highest assemble address

// These arrays hold the parameter for storage files

#define SFMAX 20
int SFA[SFMAX];      // start address of data block
int SFL[SFMAX];      // length of data block
char *SFF[SFMAX];    // filename
int SFE[SFMAX];      // execution start address
int SFR[SFMAX];      // number of records in a S19 file
int SFT[SFMAX];      // file format

int StoreCount = 0;  // number of segments to store

enum OutfileFormat { BINARY, SRECORD, SPARROW };

// organize nesting of include files

struct IncludeStackStruct
{
   FILE *fp;
   int   LiNo;
   char *Src;
} IncludeStack[100];

int IncludeLevel;


#define MAXARGS 10
int ArgPtr[MACLEV][MAXARGS+1]; // macro argument pointer per nesting level
char Label[ML];              // current label
char MacArgs[MACLEV][ML];    // macro arguments per nesting level
unsigned char Operand[ML];   // binary operand
char OpText[ML];             // operand source
char Comment[ML];            // comment source
char Scope[ML];              // for local symbols
char datebuffer [80];

// state of label definition
// defined or BSS or defined by position

#define LDEF 1
#define LBSS 2
#define LPOS 3
#define LSET 4  // only used as DefKind, SET is listed as LDEF

#define MAXLAB 8000

struct LabelStruct
{
   char *Name;     // Label name - case sensitive
   char  Type;     // M=module, ...
   int   Address;  // Range 0 - 65536
   int   Bytes;    // Length of object (string for example)
   int   Locked;   // Cannot change value
   char *DefFile;  // file of first definition ("" = command line)
   int   DefLine;  // line of first definition
   int   DefKind;  // kind of first definition: LDEF, LSET, LBSS, LPOS
   int   NumRef;   // # of references
   int  *Ref;      // list of references
   int  *Att;      // list of attributes
} lab[MAXLAB];

int Labels;        // number of labels

// maximum number of macros

#define MAXMAC 200

// special character in macros used to mark argument

#define CHAMAC '`'

struct MacroStruct
{
   char *Name;  // MACRO Name(arg,arg,...) (up to 10 arguments)
   char *Body;  // "Line1\nLine2\n ... LastLine\n"
   int  Narg;   // # of macro arguments (0-10)
   int  Cola;   // column of macro definition (for pretty printing)
} Mac[MAXMAC];

char *MacPtr[MACLEV]; // pointer inside macro body
int Macros;           // total number of macros

// ********
// StrMatch
// ********

char *StrMatch(char *s, const char *m)
{
   int i,j,k,l;

   k = strlen(s);
   l = strlen(m);

   for (j = 0 ; j <= k-l ; ++j)
   {
      if (s[j] == ';') break;  // don't search comment
      for (i = 0 ; i < l ; ++i)
      {
         if (toupper(s[j+i]) != toupper(m[i])) break;
      }
      if (i == l) return (s + j);
   }
   return NULL;
}

// Check if keyword (m) is in string (s)
// Make sure, it's not part of a larger word
// by checking the characters before and after

// ******
// StrKey
// ******

char *StrKey(char *s, const char *m)
{
   char *r = StrMatch(s,m);
   if (r) // match was true
   {
      if ((r > s && isalnum(*(r-1))) ||       // check before
         (isalnum(*(r+strlen(m))))) r = NULL; // check after
   }
   return r;
}

// ****
// isym
// ****

int isym(char c)
{
   return (c == '.' || c == '$' || c == '_' || isalnum(c));
}


// *********
// GetSymbol
// *********

char *GetSymbol(char *p, char *s)
{
   if (*p == '.') // expand local symbol
   {
      if (Scope[0])
      {
         strcpy(s,Scope);
         s += strlen(s);
         *s++ = *p++;
      }
   }
   if (*p == '_' || isalpha(*p)) while (isym(*p)) *s++ = *p++;
   *s = 0;
   return p;
}

// ***********
// GetMacroArg
// ***********

// An argument ends at a comma or at a closing parenthesis on level 0.
// Parentheses inside the argument must be balanced, characters inside
// quotes or apostrophes are not interpreted.

char *GetMacroArg(char *p, char *s)
{
   int level = 0;       // parenthesis nesting level
   int inquo = 0;       // inside quotes
   int inapo = 0;       // inside apostrophes

   p = SkipSpace(p);
   while (*p)
   {
      if (*p == '"'  && !inapo) inquo = !inquo;
      if (*p == '\'' && !inquo) inapo = !inapo;
      if (!inquo && !inapo)
      {
         if (*p == '(') ++level;
         if (*p == ')' && level == 0) break;
         if (*p == ')') --level;
         if (*p == ',' && level == 0) break;
      }
      *s++ = *p++;
   }
   *s = 0;
   return p;
}

// **********
// NextSymbol
// **********

char *NextSymbol(char *p, char *s)
{
   p = SkipSpace(p);
   p = GetSymbol(p,s);
   return p;
}

// Compare two strings ignoring case

// **********
// StrCaseCmp
// **********

int StrCaseCmp(const char *a, const char *b)
{
   unsigned int i,l,m;

   l = strlen(a);
   m = strlen(b);

   for (i=0 ; i <= l && i <= m ; ++i)
   {
      if (toupper(a[i]) < toupper(b[i])) return -1;
      if (toupper(a[i]) > toupper(b[i])) return  1;
   }
   return 0;
}

// Compare two strings ignoring case of max. length n

// ***********
// StrNCaseCmp
// ***********

int StrNCaseCmp(const char *a, const char *b, unsigned int n)
{
   unsigned int i,l,m;

   l = strlen(a);
   m = strlen(b);

   for (i=0 ; i < n && i <= l && i <= m ; ++i)
   {
      if (toupper(a[i]) < toupper(b[i])) return -1;
      if (toupper(a[i]) > toupper(b[i])) return  1;
   }
   return 0;
}

// Check if string s2 is a word in s1
// and search string is followed by a white space or symbol

// **********
// strcmpword
// **********

int strcmpword(const char *s1, const char *s2)
{
   int l = strlen(s2);
   int r = StrNCaseCmp(s1,s2,l);
   if (r == 0 && isym(s1[l])) r = 1;
   return r;
}

// ***********
// SkipHexCode
// ***********

char *SkipHexCode(char *p)
{
   int l;

   l = strlen(p);
   if (l > 20 && isdigit(p[4]) && isspace(p[5]) &&
       isxdigit(p[6]) && isxdigit(p[7]) &&
       isxdigit(p[8]) && isxdigit(p[9]) &&
       p[0] != ';')
   {
      if (SkipHex) memmove(Line,Line+20,l-19);
      else return (p+20);
   }
   return p;
}


void ErrorLine(char *p)
{
   int i,ep;
   printf("%s\n",Line);
   ep = p - Line;
   if (ep >= 0 && ep < 80)
   {
      for (i=0 ; i < ep ; ++i) printf(" ");
      printf("^\n");
      return;
   }
   ep = p - OpText;
   if (ep >= 0 && ep < 80 && *OpText)
   {
      printf("Operand: %s\n",OpText);
      for (i=0 ; i < ep+9 ; ++i) printf(" ");
      printf("^\n");
      return;
   }

}

// forward declaration

void ListSymbols(FILE *lf, int n, int lb, int ub);


#define SIZE_ERRMSG 1024

void ErrorMsg(const char *format, ...) {
   va_list args;
   char *buf;
   char *file;

   file = IncludeStack[IncludeLevel].Src;
   buf = (char *)MallocOrDie(SIZE_ERRMSG);
   if (file)
   snprintf(buf, SIZE_ERRMSG, "\n*** Error in file %s line %d:\n",
         file, LiNo);
   else
   snprintf(buf, SIZE_ERRMSG, "\n*** Error in line %d:\n",LiNo);
   va_start(args,format);
   vsnprintf(buf+strlen(buf), SIZE_ERRMSG-strlen(buf), format, args);
   va_end(args);
   fputs(Line, stdout);
   fputs(buf, stdout);
   if (lf) // not yet open while parsing command line options (-D)
   {
      fputs(Line, lf);
      fputs(buf, lf);
   }
   if (df)
   {
      fputs(Line, df);
      fputs(buf, df);
      // ListSymbols(df,Labels,0,0xffff);
   }
   free(buf);
}

void ErrorExit(const char *msg, char *ptr)
{
   ++ErrNum;
   ErrorMsg(msg);
   if (ptr) ErrorLine(ptr);
   exit(1);
}

// *********
// PrintLiNo
// *********

void PrintLiNo(void)
{
   if (WithLiNo && ListOn && !Pass) fprintf(lf,"%5d ",LiNo);
}


// *******
// PrintPC
// *******

void PrintPC(void)
{
   if (ListOn && !Pass)
   {
      PrintLiNo();
      fprintf(lf,"%4.4x",pc);
   }
}


// *******
// PrintOC
// *******

void PrintOC(int v)
{

   if (!ListOn) return;
   // special format for 32 bit load

   if (oc == 0xcd) // LDQ immediate
   {
      fprintf(lf," cd %4.4x %4.4x",(v>>16)&0xffff,v&0xffff);
      return;
   }

   // opcode value is 16 or 8 bit

   if (oc > 255) fprintf(lf," %4.4x",oc);
   else          fprintf(lf,"   %2.2x",oc);

   // postbyte

   if (pb >= 0)  fprintf(lf," %2.2x",pb);
   else          fprintf(lf,"   ");

   // address or value 16 bit, 8 bit or none

        if (ql == 2) fprintf(lf," %4.4x",v&0xffff);
   else if (ql == 1) fprintf(lf,"   %2.2x",v&0xff);
   else              fprintf(lf,"     ");
}

// *********
// PrintLine
// *********

void PrintLine(void)
{
   if (!ListOn || Pass) return;
   PrintLiNo();
   fprintf(lf,"                  %s\n",Line);
}

// ***********
// PrintPCLine
// ***********

void PrintPCLine(void)
{
   if (!ListOn || Pass) return;
   PrintPC();
   fprintf(lf,"              %s\n",Line);
}

// *************
// PrintByteLine
// *************

void PrintByteLine(int b)
{
   if (!ListOn || Pass) return;
   PrintLiNo();
   fprintf(lf,"       %2.2x",b);
   fprintf(lf,"         %s\n",Line);
}

// *************
// PrintWordLine
// *************

void PrintWordLine(int w)
{
   if (!ListOn || Pass) return;
   PrintLiNo();
   fprintf(lf,"%4.4x",w);
   fprintf(lf,"              %s\n",Line);
}

// *************
// IsInstruction
// *************

int IsInstruction(char *p)
{
   int i,l;

   for (i = 0 ; i < DimOp ; ++i)
   {
      l = strlen(Mat[i].Mne);
      if (!StrNCaseCmp(p,Mat[i].Mne,l) && !isym(p[l]))
      {
         return i;
      }
   }
   return -1; // No mnemonic
}

// ********
// NeedChar
// ********

char *NeedChar(char *p, char c)
{
   p = SkipSpace(p);
   if (*p == c) return p;
   return NULL;
}

char *ParseCaseData(char *p)
{
   p = SkipSpace(p);
        if (*p == '+') IgnoreCase = 0;
   else if (*p == '-') IgnoreCase = 1;
   else ErrorExit("Missing '+' or '-' after CASE\n",p);
   PrintLine();
   return p+1;
}

char *ParseListOption(char *p)
{
   p = SkipSpace(p);
        if (*p == '+') ListGlobal = 1;
   else if (*p == '-') ListGlobal = 0;
   else ErrorExit("Missing '+' or '-' after LIST\n",p);
   ListOn = ListGlobal;
   PrintLine();
   return p+1;
}

char *SetBSS(char *p)
{
   p = NeedChar(p,'=');
   if (!p) ErrorExit("Missing '=' in set BSS & instruction\n",p);
   p = ExtractValue(p+1,&bss);
   if (ListOn && !Pass)
   {
      PrintLiNo();
      fprintf(lf,"%4.4x              %s\n",bss,Line);
   }
   return p;
}

int StrCmp(const char *s1, const char *s2)
{
   if (IgnoreCase) return StrCaseCmp(s1,s2);
   else            return strcmp(s1,s2);
}

int StrnCmp(const char *s1, const char *s2, size_t n)
{
   if (IgnoreCase) return StrNCaseCmp(s1,s2,n);
   else            return strncmp(s1,s2,n);
}

int LabelIndex(char *p)
{
   int i;

   for (i = 0 ; i < Labels ; ++i)
   {
      if (!StrCmp(p,lab[i].Name)) return i;
   }
   return -1;
}


int AddressIndex(int a)
{
   int i;

   for (i = 0 ; i < Labels ; ++i)
   {
      if (lab[i].Address == a) return i;
   }
   return -1;
}


int MacroIndex(char *p)
{
   int i,l;

   for (i = 0 ; i < Macros ; ++i)
   {
      l = strlen(Mac[i].Name);
      if (!StrnCmp(p,Mac[i].Name,l) && !isym(p[l])) return i;
   }
   return -1;
}


// *************
// ExtractOpText
// *************

char *ExtractOpText(char *p)
{
   int l,inquo,inapo;

   l          = 0; // length of trimmed operand
   inquo      = 0; // inside quotes
   inapo      = 0; // inside apostrophes
   ForcedMode = 0; // forced direct page (-1) or extended (+1)
   OpText[0]  = 0; // empty operand text

   p = SkipSpace(p);  // text after mnemonic or pseudo op
   if (!*p) return p; // end of line

   if (*p == '<' || *p == '>')
   {
      ForcedMode = *p - 0x3d; // -1 for '<', +1 for '>'
      ++p;
   }

   // Extract operand

   if (CodeStyle == 1) // Thomson style
   {
      while (*p && *p != ' ' && l < ML-1) OpText[l++] = *p++;
   }
   else
   {
      while (*p && l < ML-1)
      {
         if (*p == '"'  && inapo == 0) inquo = !inquo;
         if (*p == '\'' && inquo == 0) inapo = !inapo;
         if (*p == ';'  && inquo == 0 && inapo == 0) break;
         OpText[l++] = *p++;
      }
      while (l && isspace(OpText[l-1])) OpText[--l] = 0;
   }
   OpText[l] = 0; // end marker
   // if (df) fprintf(df,"OpText = [%s]\n",OpText);
   return p;      // points to comment start or EOL
}

#define LABTYPES 4
struct LabelDefStruct
{
   char Name[5];
   int  Length;
   int  Type;
} LabDef[LABTYPES] =
{
   {"="   ,1, 0},
   {"EQU" ,3, 0},
   {"SET" ,3,-1},
   {"ENUM",4, 1}
};


// ***************
// CheckDefinition
// ***************

// Remember where label j is defined for the first time.
// Returns 1 for the first definition or for the same definition
// in a later pass, 0 for a further EQU or SET at another place
// (EQU is checked by value, SET may be reassigned).
// All other definitions at another place are errors.

int CheckDefinition(int j, int kind)
{
   char *site;

   site = IncludeStack[IncludeLevel].Src ? IncludeStack[IncludeLevel].Src : "";
   if (!lab[j].DefFile)
   {
      lab[j].DefFile = (char *)StrNDup(site,strlen(site));
      lab[j].DefLine = LiNo;
      lab[j].DefKind = kind;
      return 1;
   }
   if (lab[j].DefLine == LiNo && !strcmp(lab[j].DefFile,site)) return 1;
   if (kind == lab[j].DefKind && (kind == LDEF || kind == LSET)) return 0;
   if (Pass || lab[j].Address == pc) return 1;
   ++ErrNum;
   if (lab[j].DefFile[0])
      ErrorMsg("Label [%s] already defined in file %s line %d\n",
               lab[j].Name,lab[j].DefFile,lab[j].DefLine);
   else
      ErrorMsg("Label [%s] already defined on command line (-D)\n",
               lab[j].Name);
   exit(1);
}

// ***********
// DefineLabel
// ***********

char *DefineLabel(char *p, int *val, char Type)
{
   int i,j,l,v,same;
   char *rop;

   *val = UNDEF; // preset

   if (Labels > MAXLAB -2) ErrorExit("Too many labels\n",p);
   p = GetSymbol(p,Label);
   if (*p == ':') ++p; // Ignore colon after label
   l = strlen(Label);
   p = SkipSpace(p);

   // parse definition of constants or variables

   for (i=0 ; i < LABTYPES ; ++i)
   {
      if (*p == '=' || !strcmpword(p,LabDef[i].Name)) break;
   }

   if (i < LABTYPES) // label definition
   {
      p += LabDef[i].Length;   // add keyword length
      j = LabelIndex(Label);
      if (j < 0)
      {
         j = Labels;
         lab[j].Name = (char *)StrNDup(Label,l);
         lab[j].Type = Type;
         lab[j].Address = UNDEF;
         lab[j].Locked  = 1;
         lab[j].Ref = (int *)MallocOrDie(sizeof(int));
         lab[j].Att = (int *)MallocOrDie(sizeof(int));
         Labels++;
      }
      lab[j].Ref[0] = LiNo;
      lab[j].Att[0] = LDEF;
      same = CheckDefinition(j, LabDef[i].Type < 0 ? LSET : LDEF);

      ExtractOpText(p);
      if (OpText[0])
      {
         p += strlen(p);
         rop = EvalOperand(OpText,&v,0);
         if (*rop) ErrorExit("Extra text after label assignment\n",rop);
         // EQU, = and ENUM define constants: the same definition may be
         // evaluated again in every pass, but a second definition elsewhere
         // with another value is an error. SET defines a variable and may
         // be reassigned at any time.
         if (LabDef[i].Type < 0 || same || lab[j].Address == UNDEF)
             lab[j].Address = v;
         else if (Pass == 0 && v != UNDEF && lab[j].Address != v)
         {
            ++ErrNum;
            ErrorLine(p);
            ErrorMsg("*Multiple assignments for label [%s]\n"
                     "1st. value = $%4.4x   2nd. value = $%4.4x\n",
                     Label, lab[j].Address, v);
            exit(1);
         }
         *val = v;
         if (LabDef[i].Type > 0) EnumValue = v;
      }
      else if (LabDef[i].Type > 0) // ENUM
      {
         if (!same) // ENUM without value at a second place
         {
            ++ErrNum;
            ErrorMsg("Label [%s] already defined in file %s line %d\n",
                     lab[j].Name,lab[j].DefFile,lab[j].DefLine);
            exit(1);
         }
         *val = ++EnumValue;
         lab[j].Address = *val;
      }
      else ErrorExit("Missing operand\n",p);
      if (df) fprintf(df,"Define:%s=%4.4X\n",lab[j].Name,lab[j].Address);
   }
   else if (!strcmpword(p,"BSS"))
   {
      p = ExtractValue(p+4,&v);
      j = LabelIndex(Label);
      if (j < 0)
      {
         j = Labels;
         lab[j].Name = (char *)StrNDup(Label,l);
         lab[j].Type = 'B';
         lab[j].Address = UNDEF;
         lab[j].Ref = (int *)MallocOrDie(sizeof(int));
         lab[j].Att = (int *)MallocOrDie(sizeof(int));
         Labels++;
      }
      lab[j].Ref[0] = LiNo;
      lab[j].Att[0] = LBSS;
      CheckDefinition(j, LBSS);
      if (lab[j].Address >= UNDEF) lab[j].Address = bss;
      else if (lab[j].Address != bss)
      {
         ++ErrNum;
         ErrorLine(p);
         ErrorMsg("Multiple assignments for BSS label [%s]\n"
                  "1st. value = $%4.4x   2nd. value = $%4.4x\n",
                  Label,lab[j].Address,bss);
         exit(1);
      }
      *val = bss;
      bss += v;
   }
   else
   {
      j = LabelIndex(Label);
      if (j < 0)
      {
         j = Labels;
         lab[j].Name = (char *)StrNDup(Label,l);
         lab[j].Type = Type;
         lab[j].Address = pc;
         lab[j].Ref = (int *)MallocOrDie(sizeof(int));
         lab[j].Att = (int *)MallocOrDie(sizeof(int));
         Labels++;
      }
      CheckDefinition(j, LPOS);
      if (lab[j].Address == UNDEF) lab[j].Address = pc;
      else if (lab[j].Address != pc)
      {
         if (Pass)
         {
            lab[j].Address = pc;
            ++Changes;
         }
         else
         {
            ErrorMsg("Phase error label [%s]"
                     " phase 1: %4.4x   phase 2: %4.4x\n",
                     Label,lab[j].Address,pc);
            exit(1);
         }
      }
      *val = pc;
      lab[j].Ref[0] = LiNo;
      lab[j].Att[0] = LPOS;
   }
   return p;
}


void SymRefs(int i)
{
   int n;

   if (Pass) return;
   n = ++lab[i].NumRef;
   lab[i].Ref = (int *)ReallocOrDie(lab[i].Ref,(n+1)*sizeof(int));
   lab[i].Ref[n] = LiNo;
   lab[i].Att = (int *)ReallocOrDie(lab[i].Att,(n+1)*sizeof(int));
   lab[i].Att[n] = am;
}


char *EvalSymValue(char *p, int *v)
{
   int i;
   char Sym[ML];

   p = GetSymbol(p,Sym);
   for (i=0 ; i < Labels ; ++i)
   {
      if (!StrCmp(Sym,lab[i].Name))
      {
         *v = lab[i].Address;
         SymRefs(i);
         return p;
      }
   }
   AddLabel(Sym);
   *v = UNDEF;
   return p;
}


char *EvalSymBytes(char *p, int *v)
{
   int i;
   char Sym[ML];

   p = GetSymbol(p,Sym);
   for (i=0 ; i < Labels ; ++i)
   {
      if (!StrCmp(Sym,lab[i].Name))
      {
         *v = lab[i].Bytes;
         SymRefs(i);
         return p;
      }
   }
   AddLabel(Sym);
   *v = UNDEF;
   return p;
}

int Nib2Byte(char nib)
{
   if (nib >= '0' && nib <= '9') return nib - '0';
   if (nib >= 'A' && nib <= 'F') return nib - 'A' + 10;
   if (nib >= 'a' && nib <= 'f') return nib - 'a' + 10;
   return -1;
}

int Hex2Byte(char hex[])
{
   int h,l;
   h = Nib2Byte(hex[0]);
   l = Nib2Byte(hex[1]);
   if (h >= 0 && l >= 0) return (h << 4) | l;
   return -1;
}

char *ParseRealData(char *p, int ldq)
{

   int v;
   int i,mansize;
   int Sign,Exponent;
   double d;

   mansize = 3; // default mantissa size

   p = SkipSpace(p);
   memset(Operand,0,sizeof(Operand));

   if (*p == '$')
   {
      ++p;
      for (i=0 ; i <= mansize ; ++i, p+=2)
      {
          v = Hex2Byte(p);
          if (v < 0) break;
          Operand[i] = v;
      }
   }
   else
   {
      if (!StrNCaseCmp(p,"cosd(",5))
      {
         d = strtod(p+5,NULL);
         d = cos(M_PI * d / 180.0);
      }
      else d = strtod(p,NULL);
      if (d != 0)
      {
         Sign = 0;
         if (d < 0)
         {
            Sign = 0x80;
            d = -d;
         }
         d = frexp(d,&Exponent);
         Exponent += 0x80;
         if (Exponent < 1 || Exponent > 255)
         {
            ErrorMsg("Exponent %d out of range\n",Exponent);
            ++ErrNum;
            return p+strlen(p);;
         }
         Operand[0] = Exponent;
         d *= 256;
         v = d;
         Operand[1] = (v & 127) | Sign;
         d -= v;

         for (i=2 ; i < 6 ; ++i)
         {
            d *= 256;
            Operand[i] = v = d;
            d -= v;
         }
      }
   }

   // Round

   if (Operand[mansize+1] & 0x80) // rounding bit set
   {
      for (i=mansize ; i > 1 ; --i)
      {
         if (++Operand[i]) break; // no carry
      }
      if (i == 1) // carry was propagated
      {
         if (Operand[1] == 0x7f) // highest positive value
         {
            ++Operand[0];        // Increment exponent
              Operand[1] = 0;
         }
         else if (Operand[1] == 0xff)
         {
            ++Operand[0];        // Increment exponent
              Operand[1] = 0x80;
         }
         else ++Operand[1];
      }
   }

   if (!ldq)
   {
      if (!Pass)
      {
         for (i=0 ; i < mansize+1 ; ++i) PutByte(pc+i,Operand[i]);
         if (ListOn)
         {
            PrintPC();
            fprintf(lf," %2.2x %2.2x%2.2x%2.2x  ",
               Operand[0],Operand[1],Operand[2],Operand[3]);
            fprintf(lf," %s\n",Line);
         }
      }
      pc += mansize+1;
   }
   return p + strlen(p);;
}

// ****************************************************
// Parse a numeric value and store a packed IEEE 754 FP
// ****************************************************

char *ParseFloatData(char *p, int ldq)
{
   int v;
   int i,mansize;
   unsigned int u;
   double d;
   float f;

   mansize = 3; // 4 bytes IEEE 754 binary32

   p = SkipSpace(p);
   memset(Operand,0,sizeof(Operand));

   if (*p == '$')
   {
      ++p;
      for (i=0 ; i <= mansize ; ++i, p+=2)
      {
          v = Hex2Byte(p);
          if (v < 0) break;
          Operand[i] = v;
      }
   }
   else
   {
      if (!StrNCaseCmp(p,"cosd(",5))
      {
         d = strtod(p+5,NULL);
         f = (float)cos(M_PI * d / 180.0);
      }
      else
      {
         d = strtod(p,NULL);
         f = strtof(p,NULL);  // correctly rounded (nearest even)
      }
      if (isinf(f) && !isinf(d))
      {
         ErrorMsg("Float value out of range\n");
         ++ErrNum;
         return p+strlen(p);
      }
      memcpy(&u,&f,4);
      Operand[0] = u >> 24;
      Operand[1] = u >> 16;
      Operand[2] = u >>  8;
      Operand[3] = u;
   }

   if (!ldq)
   {
      if (!Pass)
      {
         for (i=0 ; i < mansize+1 ; ++i) PutByte(pc+i,Operand[i]);
         if (ListOn)
         {
            PrintPC();
            fprintf(lf," %2.2x %2.2x%2.2x%2.2x  ",
               Operand[0],Operand[1],Operand[2],Operand[3]);
            fprintf(lf," %s\n",Line);
         }
      }
      pc += mansize+1;
   }
   return p + strlen(p);;
}

// ***************
// IsFloatConstant
// ***************

// Check if text is a floating point constant as accepted by ParseRealData:
// cosd(...) or a decimal number with '.' or exponent, e.g. 3.14 -2.5e3
// Symbols like .local or Module.label are not real constants.

char *IsFloatConstant(char *p)
{
   p = SkipSpace(p);
   if (!StrNCaseCmp(p,"(float)",7)) return p+7;
   return NULL;
}

// **************
// IsRealConstant
// **************

// Check if text is a floating point constant as accepted by ParseRealData:
// cosd(...) or a decimal number with '.' or exponent, e.g. 3.14 -2.5e3
// Symbols like .local or Module.label are not real constants.

int IsRealConstant(char *p)
{
   char *q;
   int real = 0;

   p = SkipSpace(p);
   if (!StrNCaseCmp(p,"cosd(",5)) return 1;
   q = p;
   if (*q == '+' || *q == '-') ++q;
   if (!isdigit((unsigned char)*q) &&
      !(*q == '.' && isdigit((unsigned char)q[1]))) return 0;
   for ( ; *q ; ++q)
   {
      if (*q == '.' || *q == 'e' || *q == 'E') real = 1;
      else if ((*q == '+' || *q == '-') && (q[-1] == 'e' || q[-1] == 'E'));
      else if (!isdigit((unsigned char)*q)) break;
   }
   q = SkipSpace(q);
   return real && *q == 0;
}

int RelDist(int target, int base)   // target - base without int overflow
{
   long long d = (long long)target - base;
   if (d >  0x40000000LL) d =  0x40000000LL;   // clamp: far out of range anyway
   if (d < -0x40000000LL) d = -0x40000000LL;
   return (int)d;
}

void CheckReserved(int v, char *p)
{
   if (v == UNDEF) ErrorExit("Value $5A5AA5A5 is reserved (marker for undefined)\n",p);
}

char *EvalHexValue(char *p, int *v)
{
   char *EndPtr;
   unsigned long long u;
   if (!isxdigit((unsigned char)*p))          // no space or sign allowed
      ErrorExit("Illegal hex constant\n",p);
   u = strtoull(p,&EndPtr,16);                // overflow: ULLONG_MAX
   if (u > 0xffffffffULL) ErrorExit("Hex constant exceeds 32 bits\n",p);
   *v = (int)(unsigned)u;
   CheckReserved(*v,p);
   if (*EndPtr == '.' || isalpha(*EndPtr))
      ErrorExit("Illegal character after hex constant\n",EndPtr);
   return EndPtr;
}

char *EvalDecValue(char *p, int *v)
{
   int i;
   unsigned long long u = 0;

   // check for xxxxH or xxxxh hex syntax;

   for (i=0 ; i < 5 ; ++i) // allow max. 5 hex digits
      if (!isxdigit(p[i])) break;
   if (i > 0 && (p[i] == 'H' || p[i] == 'h'))
   {
      *v = (int)strtol(p,NULL,16); // max. 5 hex digits: no overflow
      CheckReserved(*v,p);
      p += i+1;                    // skip digits and 'H'
      if (*p == '.' || isalnum((unsigned char)*p))
         ErrorExit("Illegal character after hex constant\n",p);
      return p;
   }

   // check for decimal value

   while (isdigit((unsigned char)*p))
   {
      u = u*10 + (*p++ - '0');
      if (u > 0xffffffffULL) ErrorExit("Decimal constant exceeds 32 bits\n",p);
   }
   *v = (int)(unsigned)u;
   CheckReserved(*v,p);

   if (!isalpha(*p)) return p;

   if ((*p >= 'A' && *p <= 'F') || (*p >= 'a' && *p <= 'f'))
      ErrorExit("Wrong decimal constant or leading $ for hex missing\n",p);
   else
      ErrorExit("Illegal character in decimal constant\n",p);
   return p;
}


char *EvalCharValue(char *p, int *v)
{
   // a common error is to code '\' instead of '\\' for backslash.
   // we fix it here quietly by assuming that '\\' was intended
   // apostrophe would be coded as '\''

   // p points after the opening apostrophe:
   // '\'' -> p = \''  (escaped apostrophe, handled below)
   // '\'  -> p = \'   (backslash, no third apostrophe)

   if (p[0]=='\\' && p[1]=='\'' && p[2]!='\'')
   {
      *v = 0x5c; // backslash
      p+=1;      // p points to closing apostrophe
   }

   else if (*p == '\\')
   {
      ++p;
           if (*p == 'r') *v = 13;
      else if (*p == 'n') *v = 10;
      else if (*p == 'a') *v =  7;
      else if (*p == 'e') *v = 27;
      else if (*p == '0') *v =  0;
      else                *v = *p;
      if (*p) ++p;
   }
   else *v = *p++;

   if (*p != '\'' && *p != 0)
      ErrorExit("Missing ' delimiter after character operand\n",p);
   if (*p) ++p;
   return p;
}

char *EvalMultiCharValue(char *p, int *v)
{
   int i;

   *v = 0;                     // preset with zero
   for (i=0 ; i < 4 ; ++i)
   {
      if (*p == '\"' || *p == 0) break; // end quote or end of operand
      *v = (int)((unsigned)*v << 8) | (unsigned char)*p++;
   }
   if (*p == '\"') ++p;        // end quote
   else if (*p == 0) ErrorExit("Missing \" delimiter after multi character operand\n",p);
   else ErrorExit("Multi character operand too long ( > 4 )\n",p);
   CheckReserved(*v,p);
   return p;
}



char *EvalBinValue(char *p, int *v)
{
   unsigned r = 0; int n = 0;
   while(*p == ' ' || *p == '1' || *p == '0' || *p == '*' || *p == '.')
   {
      if (*p != ' ')
      {
         if (++n > 32) ErrorExit("Binary constant exceeds 32 bits\n",p);
         if (*p == '1' || *p == '*') r = (r << 1) + 1;
         else                        r <<= 1;
      }
      ++p;
   }
   *v = r;
   CheckReserved(*v,p);
   return p;
}


char *SkipToComma(char *p)
{
   while (*p && *p != ',' && *p != ';') ++p;
   return p;
}


char *op_par(char *p, int *v)
{
   char c = (*p == '[') ? ']' : ')'; // closing char
   p = EvalOperand(p+1,v,0);
   p = NeedChar(p,c);
   if (!p)
   {
      ErrorLine(p);
      ErrorMsg("Missing closing %c\n",c);
      exit(1);
   }
   return p+1;
}

// functions parsing unary operators or constants
// ==============================================

char *op_plu(char *p, int *v) { p = EvalOperand(p+1,v,12); return p; }
char *op_min(char *p, int *v) { p = EvalOperand(p+1,v,12);
           if (*v != UNDEF) { *v = (int)(0u - (unsigned)*v); CheckReserved(*v,p); } return p; }

char *op_lno(char *p, int *v) { p = EvalOperand(p+1,v,12);
                              if (*v != UNDEF) { *v = !(*v); CheckReserved(*v,p); } return p; }
char *op_bno(char *p, int *v) { p = EvalOperand(p+1,v,12);
                              if (*v != UNDEF) { *v = ~(*v); CheckReserved(*v,p); } return p; }
char *op_low(char *p, int *v) { p = EvalOperand(p+1,v,12);
                              ForcedMode=-1 ; return p; }
char *op_hig(char *p, int *v) { p = EvalOperand(p+1,v,12);
                              ForcedMode= 1 ; return p; }
char *op_prc(char *p, int *v) { *v = pc ; return p+1;}
char *op_dac(char *p, int *v) { *v = bss; return p+1;}
char *op_hex(char *p, int *v) { return EvalHexValue(p+1,v) ;}
char *op_cha(char *p, int *v) { return EvalCharValue(p+1,v);}
char *op_muc(char *p, int *v) { return EvalMultiCharValue(p+1,v);}
char *op_bin(char *p, int *v) { return EvalBinValue(p+1,v) ;}
char *op_len(char *p, int *v) { return EvalSymBytes(p+1,v) ;}

struct unaop_struct
{
   char op;
   char *(*foo)(char*,int*);
};


// table of unary operators in C style

struct unaop_struct unaop[] =
{
   {'<',&op_low}, // forced direct mode
   {'>',&op_hig}, // forced extended mode
   {'[',&op_par}, // bracket
   {'(',&op_par}, // parenthesis
   {'+',&op_plu}, // positive sign
   {'-',&op_min}, // negative sign
   {'!',&op_lno}, // logical NOT
   {'~',&op_bno}, // bitwise NOT
   {'*',&op_prc}, // program counter
   {'&',&op_dac}, // data counter
   {'$',&op_hex}, // hex constant
   { 39,&op_cha}, // char constant
   { 34,&op_muc}, // multi char constant
   {'%',&op_bin}, // binary constant
   {'?',&op_len}  // length of .BYTE data line
};

#define UNAOPS (int)(sizeof(unaop) / sizeof(struct unaop_struct))

void ExpressionOverflow(char *p)
{
   ErrorExit("Integer expression out of range\n",p);
}

int op_div(int l, int r, char *p)
{
   if (r == 0) ErrorExit("Division by zero\n",p);
   if (l == INT_MIN && r == -1) ExpressionOverflow(p);
   return l / r;
}

int op_mul(int l, int r, char *p)
{
   long long t = (long long)l * r;
   if (t < INT_MIN || t > INT_MAX) ExpressionOverflow(p);
   return l * r;
}

int op_add(int l, int r, char *p)
{
   long long t = (long long)l + r;
   if (t < INT_MIN || t > INT_MAX) ExpressionOverflow(p);
   return l + r;
}

int op_sub(int l, int r, char *p)
{
   long long t = (long long)l - r;
   if (t < INT_MIN || t > INT_MAX) ExpressionOverflow(p);
   return l - r;
}

int op_asl(int l, int r, char *p)
{
   if (r < 0 || r > 31) ExpressionOverflow(p);
   return (int)((unsigned)l << r);
}

int op_lsr(int l, int r, char *p)
{
   if (r < 0 || r > 31) ExpressionOverflow(p);
   return l < 0 ? ~(~l >> r) : l >> r;
}

int op_cle(int l, int r, char *p) { (void)p;return l <= r; }
int op_clt(int l, int r, char *p) { (void)p;return l <  r; }
int op_cge(int l, int r, char *p) { (void)p;return l >= r; }
int op_cgt(int l, int r, char *p) { (void)p;return l >  r; }
int op_ceq(int l, int r, char *p) { (void)p;return l == r; }
int op_cne(int l, int r, char *p) { (void)p;return l != r; }
int op_and(int l, int r, char *p) { (void)p;return l && r; }
int op_lor(int l, int r, char *p) { (void)p;return l || r; }
int op_xor(int l, int r, char *p) { (void)p;return (int)((UINT)l^(UINT)r);}
int op_bnd(int l, int r, char *p) { (void)p;return (int)((UINT)l&(UINT)r);}
int op_bor(int l, int r, char *p) { (void)p;return (int)((UINT)l|(UINT)r);}


struct binop_struct
{
   const char *op;
   int prio;
   int (*foo)(int,int,char *);
};

#define BINOPS 17

// table of binary operators in C style and priority

struct binop_struct binop[BINOPS] =
{
   {"*" ,11,&op_mul}, //  Multiplication
   {"/" ,11,&op_div}, //  Division
   {"+" ,10,&op_add}, //  Addition
   {"-" ,10,&op_sub}, //  Subtraction
   {"<<", 9,&op_asl}, //  bitwise left  shift
   {">>", 9,&op_lsr}, //  bitwise right shift
   {"<=", 8,&op_cle}, //  less than or equal to
   {"<" , 8,&op_clt}, //  less than
   {">=", 8,&op_cge}, //  greater than or equal to
   {">" , 8,&op_cgt}, //  greater than
   {"==", 7,&op_ceq}, //  equal to
   {"!=", 7,&op_cne}, //  not equal to
   {"^" , 5,&op_xor}, //  bitwise XOR
   {"&&", 3,&op_and}, //  logical AND
   {"&" , 6,&op_bnd}, //  bitwise AND
   {"||", 2,&op_lor}, //  logical OR
   {"|" , 4,&op_bor}  //  bitwise OR
};

// ***********
// EvalOperand
// ***********

char *EvalOperand(char *p, int *v, int prio)
{
   int  i;    // loop index
   int  l;    // length of string
   int  o;    // priority of operator
   int  r;    // return value
   int  w;    // value of right operand
   char c;    // current character

   r = UNDEF; // preset result to UNDEF

   p = SkipSpace(p);
   c = *p;

   if (c == ',' )  return p; // comma separator

   // Start parsing unary operators
   // PC represents the current program counter

   if (*p && strchr("[(+-!~<>*&$'\"%?",*p))
   {
      for (i=0 ; i < UNAOPS ; ++i)
      if (*p == unaop[i].op)
      {
          p = unaop[i].foo(p,&r);
          break;
      }
   }
   else if (ForcedHex && isxdigit(*p)) p = EvalHexValue(p,&r);
   else if (isdigit(c)) p = EvalDecValue(p,&r);    // decimal constant
   else if (isym(c))    p = EvalSymValue(p,&r);    // symbol or label
   else ErrorExit("Illegal operand\n",p);

   // Left operand has been parsed successfully
   // now look for binary operators
   //  r is left  operand
   //  w is right operand

   // the left or right operand may be UNDEFINED in phase 1
   // in that case do not perform the operation, just parse

   if (CodeStyle == 1 && *p == ' ')
   {
      *v = r;
      p += strlen(p);
      if (df) fprintf(df,"Result: %4x %d\n",r,r);
      return p;
   }
   p = SkipSpace(p);

   while (*p && strchr("*/+-<>=!&^|",*p))
   {
      // loop through all binary operators

      for (i=0 ; i < BINOPS ; ++i)
      {
         l = strlen((binop[i].op));
         if (!strncmp(p,binop[i].op,l))
         {
            if ((o = binop[i].prio) <= prio)
            {
               *v = r;
               if (CodeStyle == 1 && *p == ' ') p += strlen(p);
               if (df) fprintf(df,"Result: %4x %d\n",r,r);
               return p;
            }
            p = EvalOperand(p+l,&w,o);
            if (w == UNDEF || r == UNDEF) r = UNDEF;
            else { r = binop[i].foo(r,w,p); CheckReserved(r,p); }
            break;
         }
      }
      if (i == BINOPS)  // no valid operator
         ErrorExit("Syntax error: binary operator expected\n",p);
   }
   *v = r;
   if (CodeStyle == 1 && *p == ' ') p += strlen(p);
   if (df)
   {
      fprintf(df," -> %4x %d",r,r);
      if (*p) fprintf(df,"  Rest:%s\n",p);
      else    fprintf(df,"\n");
   }
   return p;
}

// ************
// ExtractValue
// ************

char *ExtractValue(char *p, int *v)
{
   char *r; // pointer to trailing text after value (should be none)

   p = ExtractOpText(p);        // separate value string from comment
   if (OpText[0] == 0) ErrorExit("Empty operand\n",p);
   r = EvalOperand(OpText,v,0); // evaluate integer value
   if (*r) ErrorExit("Extra text after operand\n",p);
   return p;                    // points to comment or EOL
}

// *********
// AlignFill
// *********

char *AlignFill(char *p, int *v, int *f)
{
   char *r; // pointer to text after value

   p = ExtractOpText(p);        // separate value string from comment
   if (OpText[0] == 0) ErrorExit("Empty operand\n",p);
   r = EvalOperand(OpText,v,0); // evaluate integer value
   if (*r == 0) return p;       // no fill value specified
   if (*r != '(') ErrorExit("Illegal syntax for fill value\n",p);
   r = EvalOperand(r+1,f,0);    // evaluate fill value
   return p;                    // points to comment or EOL
}

// *************
// ParseWordData
// *************

char *ParseWordData(char *p)
{
   int i,j,l,v;
   unsigned char ByteBuffer[ML];

   l = 0;
   p = SkipSpace(p);
   while (*p && *p != ';') // Parse data line
   {
      p = EvalOperand(p,&v,0);
      if (!Pass && v != UNDEF && (v < WORDMIN || v > WORDMAX))
      {
         ErrorMsg("WORD value %d out of range (%d..%d)\n",v,WORDMIN,WORDMAX);
         ErrorLine(p);
         exit(1);
      }
      ByteBuffer[l++] = v >> 8;
      ByteBuffer[l++] = v;
      p = SkipToComma(p);
      if (*p == ',') ++p;
      if (l >= ML) ErrorExit("Too many items\n",p);
   }
   if (l < 1) ErrorExit("Missing WORD data\n",p);
   j = AddressIndex(pc);
   if (j >= 0 && df) fprintf(df,"Byte label [%s] $%4.4x $%4.4x %d bytes\n",
                   lab[j].Name,lab[j].Address,pc,l);
   if (j >= 0)
   for ( ; j < Labels ; ++j) // There may be multiple lables on this address
   {
       if (lab[j].Address == pc) lab[j].Bytes = l;
   }
   if (!Pass)
   {
      for (i=0 ; i < l ; ++i)
      {
         PutByte(pc+i,ByteBuffer[i]);
         if (ListOn && (i == 0 || i == 2))
            fprintf(lf," %2.2x%2.2x",ByteBuffer[i],ByteBuffer[i+1]);
      }
      if (ListOn)
      {
         if (l == 2) fprintf(lf,"        ");
         else        fprintf(lf,"   ");
         fprintf(lf," %s\n",Line);
      }
   }
   pc += l;

   return p;
}


char *ParseLongData(char *p)
{
   int i,j,l,v;
   unsigned char ByteBuffer[ML];

   l = 0;
   p = SkipSpace(p);
   while (*p && *p != ';') // Parse data line
   {
      if (l >= ML-4) ErrorExit("Too many items\n",p);
      p = EvalOperand(p,&v,0);
      ByteBuffer[l++] = v >> 24;
      ByteBuffer[l++] = v >> 16;
      ByteBuffer[l++] = v >>  8;
      ByteBuffer[l++] = v;
      p = SkipToComma(p);
      if (*p == ',') ++p;
   }
   if (l < 4) ErrorExit("Missing LONG data\n",p);
   j = AddressIndex(pc);
   if (j >= 0 && df) fprintf(df,"LONG label [%s] $%4.4x $%4.4x %d bytes\n",
                   lab[j].Name,lab[j].Address,pc,l);
   if (j >= 0)
   for ( ; j < Labels ; ++j) // There may be multiple lables on this address
   {
       if (lab[j].Address == pc) lab[j].Bytes = l;
   }
   if (!Pass)
   {
      for (i=0 ; i < l ; ++i)
      {
         PutByte(pc+i,ByteBuffer[i]);
         if (ListOn && (i == 0 || i == 2))
            fprintf(lf," %2.2x%2.2x",ByteBuffer[i],ByteBuffer[i+1]);
      }
      if (ListOn)
      {
         fprintf(lf,"   ");
         fprintf(lf," %s\n",Line);
      }
   }
   pc += l;

   return p;
}


char *ParseFillData(char *p)
{
   int i,m,v;

   p = EvalOperand(p,&m,0);
   if (m < 0 || m > 0xffff) ErrorExit("Illegal FILL multiplier\n",p);
   p = NeedChar(p,'(');
   if (!p) ErrorExit("Missing '(' before FILL value\n",p);
   p = EvalOperand(p+1,&v,0);
   v &= 0xff;
   if (!Pass)
   {
      for (i=0 ; i < m ; ++i) PutByte(pc+i,v);
      if (ListOn)
      {
         PrintPC();
         if (m > 0) fprintf(lf," %2.2x",v);
         else       fprintf(lf,"   ");
         if (m > 1) fprintf(lf," %2.2x",v);
         else       fprintf(lf,"   ");
         if (m > 2) fprintf(lf," %2.2x",v);
         else       fprintf(lf,"   ");
         fprintf(lf," %s ; %d bytes\n",Line,m);
      }
   }
   pc += m;
   p += strlen(p);
   return p;
}

char *ListSizeInfo(char *p)
{
   int i;
   p += strlen(p);

   if (ListOn && !Pass)
   {
      PrintPC();
      fprintf(lf,"              %s",Line);
      if (ModuleStart && (i = AddressIndex(ModuleStart)) >= 0)
         fprintf(lf," ;%5d [%s]",pc-ModuleStart,lab[i].Name);
      fprintf(lf,"\n");
   }
   ModuleStart = 0;
   return p;
}


char *IncludeFile(char *p)
{
   size_t l,f;;
   char FileName[256];
   char *fp;
   p = NeedChar(p,'"');
   if (!p) ErrorExit("Missing quoted filename after INCLUDE\n",p);
   fp = FileName;
   ++p;
   while (*p != 0 && *p != '"') *fp++ = *p++;
   *fp = 0;
   if (df) fprintf(df,"fopen %s\n",FileName);
   if (IncludeLevel >= 99) ErrorExit("Too many includes nested ( >= 99)\n",p);
   sf = fopen(FileName,"r");
   if (!sf)
   {
      f = strlen(FileName);
      l = strlen(Ipa);
      if (f+l >= FNSIZE) ErrorExit("Path/Filename too long\n",p);
      if (l)
      {
         memmove(FileName+l,FileName,f+1);
         memmove(FileName,Ipa,l);
         sf = fopen(FileName,"r");
      }
      if (!sf)
      {
         printf("Could not open include file <%s>\n",FileName);
         exit(1);
      }
   }
   IncludeStack[IncludeLevel].LiNo = LiNo;
   IncludeStack[++IncludeLevel].fp = sf;
   IncludeStack[IncludeLevel].Src = (char *)StrNDup(FileName,strlen(FileName));
   PrintLine();
   LiNo = 0;
   return p+1; // skip quote after filename
}

#define SKEY 4
struct StoreStruct
{
   char Name[8];
   int  Type;
} StSt[SKEY] =
{
   {"BIN"    ,BINARY },
   {"SREC"   ,SRECORD},
   {"S19"    ,SRECORD},
   {"SPARROW",SPARROW}
};

char *ParseStoreData(char *p)
{
   int Start,Length,FileFormat,Entry,i;
   char *Filename,*EndPtr,*q;

   if (Pass) return p + strlen(p); // continue on last pass (0) only
   p = EvalOperand(p,&Start,0);
   if (Start < 0 || Start > 0xffff)
   {
      ErrorMsg("Illegal start address for STORE %d\n",Start);
      ErrorLine(p);
      exit(1);
   }
   p = NeedChar(p,',');
   if (!p)
   {
      ErrorMsg("Missing ',' after start address\n");
      exit(1);
   }
   p = EvalOperand(p+1,&Length,0);
   if (Length < 0 || Length > 0x10000)
   {
      ErrorMsg("Illegal length for STORE %d\n",Length);
      ErrorLine(p);
      exit(1);
   }
   p = NeedChar(p,',');
   if (!p)
   {
      ErrorMsg("Missing ',' after length\n");
      exit(1);
   }
   p = NeedChar(p+1,'"');
   if (!p)
   {
      ErrorMsg("Missing quote for filename\n");
      exit(1);
   }
   EndPtr = ++p;
   while (*EndPtr != '\0' && *EndPtr != '"') ++EndPtr;
   Filename = (char *)StrNDup(p, EndPtr - p);
   FileFormat = BINARY;
   Entry = -1;
   p = NeedChar(EndPtr+1,',');
   if (p)
   {
      for (i=0 ; i < SKEY ; ++i)
      {
         q = StrMatch(p+1,StSt[i].Name);
         if (q) break;
      }
      if (i == SKEY) ErrorExit("Unknown output file format\n",p);
      FileFormat = StSt[i].Type;
      p = q + strlen(StSt[i].Name);
      q = NeedChar(p,',');
      if (q)
      {
         p = EvalOperand(q+1,&Entry,0);
         if (Entry == UNDEF) ErrorExit("Undefined start address\n",q);
         if (Entry < 0 || Entry > 0xffff)
         {
            ErrorMsg("Illegal execution start address for STORE %d\n",Entry);
            ErrorLine(p);
            exit(1);
         }
      }
   } else p = EndPtr+1;
   p = SkipSpace(p);
   if (*p != 0 && *p != ';') ErrorExit("STORE syntax error\n",p);

   if (Start + Length > 0x10000)
   {
      ErrorMsg("STORE range exceeds 64 KB: %4.4x + %d\n",Start,Length);
      ErrorLine(p);
      exit(1);
   }
   if (StoreCount >= SFMAX)
   {
      ErrorMsg("Too many STORE commands (max. %d)\n",SFMAX);
      ErrorLine(p);
      exit(1);
   }
   SFA[StoreCount] = Start;
   SFL[StoreCount] = Length;
   SFE[StoreCount] = Entry;
   SFF[StoreCount] = Filename;
   SFT[StoreCount] = FileFormat;
   ++StoreCount;
   PrintLine();
   p += strlen(p);
   return p;
}



char *ParseLoadData(char *p)
{
   int Start,Size,Advance;
   char *Filename,*EndPtr;
   FILE *lp;
   size_t n;

   p = SkipSpace(p);

   Advance = 1;
   if (*p == '\"')
   {
      if (pc < 0) ErrorExit("Undefined program counter (missing ORG)\n",p);
      Start = pc;
   }
   else
   {
      Advance = 0;
      p = EvalOperand(p,&Start,0);

      if (Start < 0 || Start > 0xffff)
      {
         ErrorMsg("Illegal start address for LOAD %d\n",Start);
         ErrorLine(p);
         exit(1);
      }
      p = NeedChar(p,',');
      if (!p)
      {
         ErrorMsg("Missing ',' after start address\n");
         exit(1);
      }
      p = NeedChar(p+1,'"');
      if (!p)
      {
         ErrorMsg("Missing quote for filename\n");
         exit(1);
      }
   }
   EndPtr = ++p;
   while (*EndPtr != '\0' && *EndPtr != '"') ++EndPtr;
   Filename = (char *)StrNDup(p, EndPtr - p);
   PrintLine();
   lp = fopen(Filename,"rb");
   if (!lp) ErrorExit("Could not LOAD file\n",p);
   fseek(lp,0,SEEK_END);
   Size = ftell(lp);
   rewind(lp);
   if (Start + Size > 0x10000)
   {
      ErrorMsg("LOADING %4.4x to %4.4x violates 64K size\n",
         Start,Start+Size);
      exit(1);
   }

   if (!Pass && Size > 0)
   {
      n = fread(ROM+Start,Size,1,lp);
      if (n != 1) ErrorExit("Load error\n",p);
   }
   fclose(lp);
   if (Advance) pc += Size;
   p += strlen(p);
   return p;
}


char *ParseBSSData(char *p)
{
   int m;

   p = ExtractValue(p,&m);
   if (m < 1 || m > 32767)
   {
      ErrorMsg("Illegal BSS size %d\n",m);
      ErrorLine(p);
      exit(1);
   }
   if (ListOn && !Pass)
   {
      PrintLiNo();
      fprintf(lf,"%4.4x              %s\n",bss,Line);
   }
   bss += m;
   return p;
}


char *ParseCPUData(char *p)
{
   p = SkipSpace(p);
   if (*p == '=') ++p;
   p = EvalOperand(p,&CPU,0);
   if (CPU == 6809)
   {
      DimOp = DIMOP_6809;
      RegisterNames = Register_6809;
   }
   else if (CPU == 6309)
   {
      DimOp = DIMOP_6309;
      RegisterNames = Register_6309;
   }
   else
   {
      ErrorMsg("Unknown CPU %d - use 6809 or 6309\n",CPU);
      ErrorLine(p);
      exit(1);
   }
   if (ListOn && !Pass)
   {
      PrintLiNo();
      fprintf(lf,"%4d              %s\n",CPU,Line);
   }
   return p;
}


char *ParseOnOff(char *p, int *v)
{
   p = SkipSpace(p);
        if (*p == '1') *v = 1;
   else if (*p == '0') *v = 0;
   else if (!StrNCaseCmp(p,"ON" ,2)) *v = 1;
   else if (!StrNCaseCmp(p,"OFF",3)) *v = 0;
   else ErrorExit("Unknown option\n",p);
   if (ListOn && !Pass)
   {
      PrintLiNo();
      fprintf(lf,"                  %s\n",Line);
   }
   return p + strlen(p);
}


char *ParseBitData(char *p)
{
   int i,v;

   v = 0;
   for (i=0 ; i < 8 ; ++i)
   {
      v <<= 1;
      p = SkipSpace(p+1);
      if (*p == '*') v |= 1;
      else if (*p != '.')
         ErrorExit("use only '*' for 1 and '.' for 0 in BITS statement\n",p);
   }
   if (!Pass) PutByte(pc,v); // store also with LIST - or MACLIST OFF
   if (ListOn && !Pass)
   {
      PrintPC();
      fprintf(lf," %2.2x           ",v);
      fprintf(lf,"%s\n",Line);
   }
   ++pc;
   return p + strlen(p);
}

char *ParseCmapData(char *p)
{
   int i,v,scanline;

   v = 0;
   if (*p >= '0' && *p < '8') scanline = *p - '0';
   else                       scanline = -1;

   for (i=0 ; i < 8 ; ++i)
   {
      v <<= 1;
      p = SkipSpace(p+1);
      if (*p == '*') v |= 1;
      else if (*p != '.')
         ErrorMsg("use only '*' for 1 and '.' for 0 in CMAP statement\n",p);
   }
   if (!Pass)
   {
      if (ListOn) PrintPC();
      if (scanline < 0) PutByte(pc,v);
      else
      {
         if (pc+2*scanline-7 < 0)
            ErrorExit("CMAP scanline address below $0000\n",p);
         PutByte(pc+2*scanline-7,v);
      }
      if (ListOn)
      {
         fprintf(lf," %2.2x       ",v);
         fprintf(lf,"%s\n",Line);
      }
   }
   ++pc;
   return p + strlen(p);
}

char *ParseASCII(char *p, unsigned char b[], int *l)
{
   char Delimiter;
   int Start = *l; // index of first character of this string

   Delimiter = *p++;
   while (*p && *p != Delimiter && *l < ML-1)
   {
      if (*p == '\\') // special character CR, LF, NULL
      {
         ++p;
              if (*p == 'r') b[*l] = 13; // return
         else if (*p == 'f') b[*l] = 12; // form feed
         else if (*p == 'n') b[*l] = 10; // new line
         else if (*p == 't') b[*l] =  9; // tab
         else if (*p == 'a') b[*l] =  7; // alert
         else if (*p == 'e') b[*l] = 27; // escape
         else if (*p == '0') b[*l] =  0; // zero
         else if (*p == 'b') b[*l] = 29; // bold colour
         else if (*p == 's') b[*l] = 28; // standard colour
         else b[*l] = *p;
         ++(*l);
         ++p;
      }
      else
      {
         b[(*l)++] = *p++;
      }
   }
   if (*p == Delimiter) ++p;
   if (*p == '^')
   {
      if (*l == Start) ErrorExit("Empty string before '^'\n",p);
      b[(*l)-1] |= 0x80; // Set bit 7 of last char
      ++p;
   }
   return p;
}

void CheckHA(char *p)
{
   if (*p < '@' || *p > 'Z') ErrorExit("Illegal character for hashed ASCII\n",p);
}

// *************
// ParseByteData
// *************

// ByteOnly = 1 (FCB, DB): each value is stored as one byte (-128..255),
// ByteOnly = 0 (BYTE, FCC, BHEX): values outside the byte range
//                                 are stored as 16 bit words

char *ParseByteData(char *p, int ByteOnly)
{
   int i,j,l,v;
   unsigned char ByteBuffer[ML];
   char Delimiter;

   p = SkipSpace(p);
   l = 0;
   if (strlen(p) >= ML) ErrorExit("Too many items\n",p);
   while (*p && *p != ';') // Parse data line
   {
      if (CodeStyle == 1 && *p == ' ') break;
      else p = SkipSpace(p);
      if (*p == ',') ErrorExit("Missing data item\n",p);
      Delimiter = *p;
      if (!strncmp(p,"$DATE",5))
      {
         if ((l + strlen(datebuffer)) >= ML) ErrorExit("Too many items\n",p);
         strcpy((char *)ByteBuffer+l,datebuffer);
         l += strlen(datebuffer);
         p += 5;
      }
      else if (Delimiter == '"') //  || Delimiter == '\'')
      {
         i = l; // remember start of string
         p = ParseASCII(p,ByteBuffer,&l);
      }
      else if (Delimiter == '#' && p[1] == '"' && p[5] == '"') // Hashed ASCII
      {
         CheckHA(p+2);
         CheckHA(p+3);
         CheckHA(p+4);
         v = p[4]-64 + 27 * (p[3]-64 + 27 * (p[2]-64));
         ByteBuffer[l++] = v >> 8;   // big endian
         ByteBuffer[l++] = v & 0xff;
         p += 6;
      }
      else
      {
         v = UNDEF;
         p = EvalOperand(p,&v,0);
         if (v == UNDEF && !Pass)
            ErrorExit("Undefined symbol in BYTE data\n",p);
         if (!Pass && v != UNDEF && ByteOnly && (v < BYTEMIN || v > BYTEMAX))
         {
            ErrorMsg("FCB value %d out of range (%d..%d)\n",v,BYTEMIN,BYTEMAX);
            ErrorLine(p);
            exit(1);
         }
         if (!Pass && v != UNDEF && (v < WORDMIN || v > WORDMAX))
         {
            ErrorMsg("value %d out of range\n",v);
            ErrorLine(p);
            exit(1);
         }
         if (!ByteOnly && (v < BYTEMIN || v > BYTEMAX)) ByteBuffer[l++] = (v >> 8) & 255;
         ByteBuffer[l++] = v & 0xff;
      }
      if (CodeStyle == 1 && *p == ' ') break;
      p = SkipToComma(p);
      if (*p == ',')
      {
          ++p;
          if (*p == 0) ErrorExit("Missing data after comma\n",p);
      }
   }
   if (l < 1) ErrorExit("Missing byte data\n",p);
   j = AddressIndex(pc);
   if (j >= 0)
   for ( ; j < Labels ; ++j) // There may be multiple lables on this address
   {
       if (lab[j].Address == pc) lab[j].Bytes = l;
   }
   if (j >= 0 && df) fprintf(df,"Byte label [%s] $%4.4x $%4.4x %d bytes\n",
                   lab[j].Name,lab[j].Address,pc,l);
   if (!Pass)
   {
      for (i=0 ; i < l ; ++i)
      {
         PutByte(pc+i,ByteBuffer[i]);
         if (ListOn && i < 4) fprintf(lf," %2.2x",ByteBuffer[i]);
      }
      if (ListOn)
      {
         for (i=l ; i < 4 ; ++i) fprintf(lf,"   ");
         fprintf(lf,"  %s\n",Line);
      }
   }
   pc += l;
   ForcedHex = 0;
   return p;
}


// *************
// Parsebit5Data
// *************

char *Parsebit5Data(char *p)
{
   char c;
   int i,v;

   p = SkipSpace(p);
   if (strlen(p) < 7 || p[0] != '"' || p[6] != '"')
      ErrorExit("Need 5 character string\n",p);

   // pack 5 characters into 20 bit

   // '?' ->  0
   // ' ' ->  1
   // 'A' ->  2
   // 'Z' -> 27
   // '2' -> 28
   // '3' -> 29

   v = 0;
   for (i=4 ; i > 0 ; --i)
   {
      c = p[i];
      if (c == ' ') c = 0x40;
      if (c == '2') c = 'Z'+1;
      if (c == '3') c = 'Z'+2;
      if (c < '?' || c > 'Z'+2) ErrorExit("illegal character\n",p);
      v = (v << 5) | (c - '?');
   }
        if (p[5] == 'C') v |= (1 << 20);
   else if (p[5] == 'D') v |= (2 << 20);
   else if (p[5] == 'R') v |= (3 << 20);
   else if (p[5] == 'W') v |= (4 << 20);

   if (!Pass)
   {
      if (ListOn) fprintf(lf," %6.6x       %s\n",v,Line);
      for (i=2 ; i >= 0 ; --i)
      {
         PutByte(pc+i,v);
         v >>= 8;
      }
   }
   pc += 3;
   return p+7;
}

// ***************
// ParseSubroutine
// ***************

char *ParseSubroutine(char *p)
{
   p = SkipSpace(p);
   DefineLabel(p,&ModuleStart,'M');
   strcpy(Scope,Label);
   if (!Pass && ListOn)
   {
      fprintf(lf,"              %s\n",Line);
   }
   return p;
}

// ******
// EndSub
// ******

char *EndSub(char *p)
{
   p = ListSizeInfo(p);
   Scope[0] = 0;
   ModuleStart = 0;
   return p;
}

// Functions for pseudo ops

// ###

char *ps_bit5(char *p)   { PrintPC(); return Parsebit5Data(p);}
char *ps_bits(char *p)   {            return ParseBitData(p); }
char *ps_bss(char *p)    {            return ParseBSSData(p); }
char *ps_byte(char *p)   { PrintPC(); return ParseByteData(p,0); }
char *ps_fcb(char *p)    { PrintPC(); return ParseByteData(p,1); }
char *ps_case(char *p)   {            return ParseCaseData(p); }
char *ps_cmap(char *p)   {            return ParseCmapData(p); }
char *ps_cpu(char *p)    {            return ParseCPUData(p); }
char *ps_end(char *p)    { PrintLine(); ForcedEnd = 1; return p; }
char *ps_endsub(char *p) {            return EndSub(p); }
char *ps_fill(char *p)   {            return ParseFillData(p); }
char *ps_formln(char *p) { FormLn = atoi(p); PrintByteLine(FormLn); return p; }
char *ps_ignore(char *p) { PrintLine(); return p; }
char *ps_include(char *p){            return IncludeFile(p); }
char *ps_list(char *p)   {            return ParseListOption(p); }
char *ps_load(char *p)   {            return ParseLoadData(p); }
char *ps_long(char *p)   { PrintPC(); return ParseLongData(p); }
char *ps_maclist(char *p){            return ParseOnOff(p,&MacList); }
char *ps_real(char *p)   {            return ParseRealData(p,0); }
char *ps_float(char *p)  {            return ParseFloatData(p,0); }
char *ps_size(char *p)   {            return ListSizeInfo(p); }
char *ps_store(char *p)  {            return ParseStoreData(p); }
char *ps_string(char *p) { PrintPC(); return ParseByteData(p,0); }
char *ps_subr(char *p)   { PrintPC(); return ParseSubroutine(p); }
char *ps_word(char *p)   { PrintPC(); return ParseWordData(p); }
char *ps_bhex(char *p)   { PrintPC(); ForcedHex=1; return ParseByteData(p,0); }

char *ps_align(char *p)
{
   int a,dal,fill;

   p = SkipSpace(p);
   if (*p == '&')
   {
      ++p;
      dal  = 1;               // data align
      fill = Preset;
      if (bss < 0) ErrorExit("Align Data Address undefined\n",p);
   }
   else                       // PC align
   {
      if (*p == '*') ++p;
      dal  = 0;               // data align = false
      fill = 0x12  ;          // NOP
      if (pc < 0) ErrorExit("Align PC undefined\n",p);
   }

   p = AlignFill(p,&a,&fill);
   if (a < 1 || a > 0x7fff) ErrorExit("Illegal align parameter\n",p);
   if (fill < -128 || fill > 255) ErrorExit("Illegal fill value\n",p);

   if (dal)
   {
      a = (a - bss % a) % a;
      if (bss + a > 0x10000) ErrorExit("ALIGN exceeds 64 KB\n",p);
      while (a--) ROM[bss++] = fill;
   }
   else
   {
      a = (a - pc  % a) % a;
      if (pc + a > 0x10000) ErrorExit("ALIGN exceeds 64 KB\n",p);
      while (a--) ROM[pc++]  = fill;
   }
   PrintPCLine();
   return p;
}

// ******
// ps_org
// ******

char *ps_org(char *p)
{
   p = ExtractValue(p,&pc);
   if (pc < 0 || pc > 0x10000)
   {
      ErrorMsg("Illegal ORG address %d\n",pc);
      ErrorLine(p);
      exit(1);
   }
   PrintPCLine();
   return p;
}

// *****
// SetPC
// *****

char *SetPC(char *p)
{
   p = NeedChar(p,'=');
   if (p) return ps_org(p+1);
   ErrorExit("Setting PC with \"* = address\" syntax error\n",p);
   return p;
}

char *ps_rmb(char *p)
{
   int size;
   p = ExtractValue(p,&size);
   if (size < 0)
   {
      ErrorMsg("Only theoretical physicists are allowed to reserve "
               "a negative amount of space: %d bytes\n", size);
      ErrorLine(p);
      exit(1);
   }
   if ((long long)pc + size > 0x10000LL)
   {
      ErrorMsg("RMB exceeds 64 KB: %d bytes at $%4.4x\n",size,pc);
      ErrorLine(p);
      exit(1);
   }
   PrintPCLine();
   pc+=size;
   p += strlen(p);
   return p;
}

char *ps_sect(char *p)
{
   char *q;

   q = StrMatch(p,"LOC=");
   if (q) q = EvalOperand(q+4,&pc,0);
   PrintPCLine();
   return p;
}

char *ps_setdp(char *p)
{
   p = ExtractValue(p,&DP);
   if (DP > 255) DP >>= 8;      // alternate DP assignment
   if (DP < 0 || DP > 255)
   {
      ErrorMsg("Illegal direct page value %d\n",DP);
      ErrorLine(p);
      exit(1);
   }
   PrintByteLine(DP);
   return p;
}

struct PseudoStruct
{
   const char *keyword;
   char *(*foo)(char *);
};

struct PseudoStruct PseudoTab[] =
{
   {"ALIGN"     , &ps_align  },
   {"BITS"      , &ps_bits   },
   {"BSS"       , &ps_bss    },
   {"BYTE"      , &ps_byte   },
   {"C5TO3"     , &ps_bit5   },
   {"CASE"      , &ps_case   },
   {"CMAP"      , &ps_cmap   },
   {"CPU"       , &ps_cpu    },
   {"END"       , &ps_end    },
   {"ENDMOD"    , &ps_endsub }, // alias to ENDSUB
   {"ENDSUB"    , &ps_endsub },
   {"EXTERN"    , &ps_ignore },
   {"FCB"       , &ps_fcb    },
   {"DB"        , &ps_fcb    }, // alias to FCB
   {"FCC"       , &ps_string },
   {"FDB"       , &ps_word   },
   {"DW"        , &ps_word   }, // alias to FDB
   {"FILL"      , &ps_fill   },
   {"FORMLN"    , &ps_formln },
   {"INCLUDE"   , &ps_include},
   {"INTERN"    , &ps_ignore },
   {"LIST"      , &ps_list   },
   {"LOAD"      , &ps_load   },
   {"LONG"      , &ps_long   },
   {"MACLIST"   , &ps_maclist},
   {"MODULE"    , &ps_subr   }, // alias to SUBROUTINE
   {"ORG"       , &ps_org    },
   {"RMB"       , &ps_rmb    },
   {"DS"        , &ps_rmb    }, // alias to RMB
   {"REAL"      , &ps_real   },
   {"FLOAT"     , &ps_float  },
   {"SECT"      , &ps_sect   },
   {"SETDP"     , &ps_setdp  },
   {"SIZE"      , &ps_size   },
   {"STORE"     , &ps_store  },
   {"SUBROUTINE", &ps_subr   },
   {"TTL"       , &ps_ignore },
   {"WORD"      , &ps_word   },
   {"BHEX"      , &ps_bhex   }  // force hex numerics
};

#define PSEUDOS (int)(sizeof(PseudoTab) / sizeof(struct PseudoStruct))

// keywords handled outside of PseudoTab
int IsKeyword(char *p)
{
   static const char *Key[] = {"IF","IFDEF","IFNDEF","ELSE","ENDIF",
                               "MACRO","ENDM","EQU","SET","ENUM"};
   int i;

   p = SkipSpace(p);
   for (i=0 ; i < (int)(sizeof(Key)/sizeof(Key[0])) ; ++i)
      if (!strcmpword(p,Key[i])) return 1;
   return 0;
}

int IsPseudo(char *p)
{
   int i;

   p = SkipSpace(p);

   for (i=0 ; i < PSEUDOS ; ++i)
   if (!strcmpword(p,PseudoTab[i].keyword)) return i; // hit
   return -1;
}

char *CheckPseudo(char *p)
{
   int i;

   p = SkipSpace(p);

   for (i=0 ; i < PSEUDOS ; ++i)
   if (!strcmpword(p,PseudoTab[i].keyword))
   {
      if (pc < 0)
      {
         static const char *Emit[] = {"BITS","BYTE","FCB","DB","FCC","FDB","DW",
                                      "FILL","LONG","REAL","WORD","RMB","DS",
                                      "BHEX","C5TO3","CMAP",NULL};
         int k;
         for (k=0 ; Emit[k] ; ++k)
            if (!strcmp(PseudoTab[i].keyword,Emit[k]))
               ErrorExit("Undefined program counter (missing ORG)\n",p);
      }
      p = PseudoTab[i].foo(p+strlen(PseudoTab[i].keyword));
      if (pc > 0x10000)
         ErrorExit("Program counter overflow\n",p);
      return NULL; // flag for pseudo op processed
   }
   return p;
}


void AddLabel(char *p)
{
   int i,l;

   if (Labels > MAXLAB -2)
   {
      ++ErrNum;
      ErrorMsg("Too many labels (> %d)\n",MAXLAB);
      ErrorLine(p);
      exit(1);
   }
   l = strlen(p);

   // test for mnemonic

   for (i=0 ; i < DimOp ; ++i)
   {
      if (!StrCaseCmp(p,Mat[i].Mne))
      {
         ErrorMsg("Use of reserved mnemonic <%s> as label or operand\n",p);
         ErrorLine(p);
         exit(1);
      }
   }

   // test for pseudos

   for (i=0 ; i < PSEUDOS ; ++i)
   {
      if (!StrCaseCmp(p,PseudoTab[i].keyword))
      {
         ErrorMsg("Use of reserved keyword <%s> as label or operand\n",p);
         ErrorLine(p);
         exit(1);
      }
   }

   lab[Labels].Address = UNDEF;
   lab[Labels].Name = (char *)StrNDup(p,l);
   lab[Labels].Ref = (int *)MallocOrDie(sizeof(int));
   lab[Labels].Att = (int *)MallocOrDie(sizeof(int));
   lab[Labels].Ref[0] = LiNo;
   lab[Labels].Att[0] = 0;
   Labels++;
}


// ***************
// RemoveLastLabel
// ***************

// Remove the symbol that AddLabel just created and free its memory

void RemoveLastLabel(void)
{
   --Labels;
   free(lab[Labels].Name);
   free(lab[Labels].Ref);
   free(lab[Labels].Att);
   free(lab[Labels].DefFile);
   memset(&lab[Labels],0,sizeof(lab[Labels]));
}

void CheckSkip(void)
{
   int i;

   Skipping = 0;
   for (i=1 ; i <= IfLevel ; ++i) Skipping |= SkipLine[i];
}

int CheckCondition(char *p)
{
   int r,v,Ifdef,Ifndef,Ifval,nl;
   r = 0;
   if (*p == '#') ++p; // old syntax #if, #endif, etc.
   if (!strcmpword(p,"error"))
   {
      CheckSkip();
      if (Skipping) return 0;     // Include line in listing
      if (Pass) return 1;         // addresses are final in the last pass only
      ErrorMsg("%s\n",p+6);
      ErrorLine(p);
      exit(1);
   }
   Ifdef  = !strcmpword(p,"ifdef");
   Ifndef = !strcmpword(p,"ifndef");
   Ifval  = !strcmpword(p,"if");
   if (Ifdef || Ifndef || Ifval)
   {
      r = 1;
      IfLevel++;
      if (IfLevel > 9) ErrorExit("More than 9  IF or IFDEF conditions nested\n",p);
      if (Ifdef)
      {
         nl = Labels;
         p = EvalOperand(p+6,&v,0);
         if (Labels == nl+1 && lab[nl].Address == UNDEF) RemoveLastLabel(); // IFDEF must not create a symbol
         SkipLine[IfLevel] = v == UNDEF;
      }
      else if (Ifndef)
      {
         nl = Labels;
         p = EvalOperand(p+7,&v,0);
         if (Labels == nl+1 && lab[nl].Address == UNDEF) RemoveLastLabel();
         SkipLine[IfLevel] = v != UNDEF;
      }
      else // if (Ifval)
      {
         p = EvalOperand(p+3,&v,0);
         SkipLine[IfLevel] = v == UNDEF || v == 0;
      }
      CheckSkip();
      if (ListOn && !Pass)
      {
         PrintLiNo();
         if (SkipLine[IfLevel])
            fprintf(lf,"%4.4x FALSE    %s\n",SkipLine[IfLevel],Line);
         else
            fprintf(lf,"0000 TRUE     %s\n",Line);
      }
      if (df) fprintf(df,"%5d %4.4x          %s\n",LiNo,SkipLine[IfLevel],Line);
   }
   else if (!strcmpword(p,"else"))
   {
      r = 1;
      if (IfLevel < 1) ErrorExit("else without if\n",p);
      SkipLine[IfLevel] = !SkipLine[IfLevel];
      CheckSkip();
      PrintLiNo();
      if (ListOn && !Pass) fprintf(lf,"              %s\n",Line);
   }
   if (!strcmpword(p,"endif"))
   {
   if (df) fprintf(df,"inside Check endif\n");
      r = 1;
      IfLevel--;
      PrintLiNo();
      if (ListOn && !Pass) fprintf(lf,"              %s\n",Line);
      if (IfLevel < 0)
         ErrorExit("endif without if\n",p);
      CheckSkip();
      if (df) fprintf(df,"ENDIF SkipLevel[%d]=%d\n",IfLevel,SkipLine[IfLevel]);
   }
   return r;
}


int RegisterSize(int n)
{
   char r;

   if (!StrNCaseCmp(Mat[n].Mne,"LDMD" ,4)) return 1;
   if (!StrNCaseCmp(Mat[n].Mne,"CWAI" ,4)) return 1;
   if (!StrNCaseCmp(Mat[n].Mne,"DIVD" ,4)) return 1;
   if (!StrNCaseCmp(Mat[n].Mne,"BITMD",5)) return 1;

   r = Mat[n].Mne[strlen(Mat[n].Mne)-1];

   if (r == 'A' || r == 'B' || r == 'C' || r == 'E' || r == 'F') return 1;
   if (r == 'D' || r == 'X' || r == 'Y' || r == 'W') return 2;
   if (r == 'S' || r == 'U') return 2;
   if (r == 'Q') return 4;

   ErrorMsg("Illegal register name [%c]\n",r);
   exit(1);
}


char *ScanRegister(char *p, int *v)
{
   int i;
   char *q;

   p = SkipSpace(p);
   for (i=15 ; i >= 0 ; --i)
   {
      if (!StrNCaseCmp(RegisterNames[i],p,strlen(RegisterNames[i]))) break;
   }
   if (i < 0) ErrorExit("Unknown register name or wrong CPU set\n",p);
   *v = i;
   q = p + strlen(RegisterNames[i]);
   q = SkipSpace(q);
   return q;
}


char *TFMRegister(char *p, int *v)
{
   int i;

   for (i=4 ; i >= 0 ; --i)
   {
      if (RegisterNames[i][0] == toupper(*p)) break;
   }
   if (i < 0) ErrorExit("Illegal register name for TFM or wrong CPU set\n",p);
   *v = i;
   return p+1;
}


void OperandError(char *p)
{
   ErrorExit("Syntax error in operand\n",p);
}


int PostIndex(int reg,char *p)
{
   switch(*p)
   {
      case 'x':
      case 'X': if (reg < 0) reg = 0x00; else OperandError(p); break;
      case 'y':
      case 'Y': if (reg < 0) reg = 0x20; else OperandError(p); break;
      case 'u':
      case 'U': if (reg < 0) reg = 0x40; else OperandError(p); break;
      case 's':
      case 'S': if (reg < 0) reg = 0x60; else OperandError(p); break;
      default : OperandError(p);
   }
   return reg;
}


// ************
// PostIndexReg
// ************

int PostIndexReg(int reg,char *p)
{
   reg = PostIndex(reg,p);
   if (*(++p)) OperandError(p);
   return reg;
}

/* special postbyte codes for W register operand

   8F     ,W
   90    [,W]
   AF   ea,W
   B0  [ea,W]
   CF     ,W++
   D0    [,W++]
   EF   ,--W
   F0  [,--W]
*/

// **********
// PostIndexW
// **********

int PostIndexW(int reg,char *p)
{
   if (*p == 'w' || *p == 'W')
   {
      if (CPU == 6309) return 0xf;
      else OperandError(p);
   }
   return PostIndex(reg,p);
}

// ***********
// SetPostByte
// ***********

// ************
// CheckOffset8
// ************

// A forced 8 bit offset (operand with '<') must be in the signed range

void CheckOffset8(int off, char *p)
{
   if (!Pass && off != UNDEF && (off < -128 || off > 127))
   {
      ++ErrNum;
      ErrorMsg("8 bit offset out of range (%d)\n",off);
      ErrorLine(p);
      exit(1);
   }
}

int SetPostByte(char *p, int *v)
{
   int inc,dec,reg,amo,off,ind,opl,hasoff;

   ind =  0;  // indirect bit
   inc =  0;  // auto increment counter
   dec =  0;  // auto decrement counter
   reg = -1;  // index  register
   amo = -1;  // address mode bits
   off =  0;  // constant offset
   opl = strlen(p);

   // indirect

   if (df) fprintf(df,"indirect check %c %c\n",p[0],p[opl-1]);
   if (p[0] == '[' && p[opl-1] == ']')
   {
      ind = 0x10;
      p[opl-1] = 0;
      opl-=2;
      ++p;
      if (df) fprintf(df,"is indirect <%s>\n",p);
   }

   if (df && strlen(p) > 2)
      fprintf(df,"Check R,R: %c%c%c\n",toupper(p[0]),p[1],toupper(p[2]));

   // A,R

   if (toupper(p[0]) == 'A' && p[1] == ',')
   {
      reg = PostIndexReg(reg,p+2);
      ql = 0;
      return (0x80 | reg | ind | 0x06);
   }

   // B,R

   if (toupper(p[0]) == 'B' && p[1] == ',')
   {
      reg = PostIndexReg(reg,p+2);
      ql = 0;
      return (0x80 | reg | ind | 0x05);
   }

   // D,R

   if (toupper(p[0]) == 'D' && p[1] == ',')
   {
      reg = PostIndexReg(reg,p+2);
      ql = 0;
      return (0x80 | reg | ind | 0x0b);
   }

   // E,R

   if (toupper(p[0]) == 'E' && p[1] == ',')
   {
      if (CPU != 6309) OperandError(p);   // E,R: 6309 only
      reg = PostIndexReg(reg,p+2);
      ql = 0;
      return (0x80 | reg | ind | 0x07);
   }

   // F,R

   if (toupper(p[0]) == 'F' && p[1] == ',')
   {
      if (CPU != 6309) OperandError(p);   // F,R: 6309 only
      reg = PostIndexReg(reg,p+2);
      ql = 0;
      return (0x80 | reg | ind | 0x0a);
   }

   // W,R

   if (toupper(p[0]) == 'W' && p[1] == ',')
   {
      if (CPU != 6309) OperandError(p);   // W,R: 6309 only
      reg = PostIndexReg(reg,p+2);
      ql = 0;
      return (0x80 | reg | ind | 0x0e);
   }

   // PC relative

   if (df) fprintf(df,"check PC relative %d [%s],<%s>\n",opl,p,p+opl-3);
   // n,PC : n is the offset (like lwasm and the Motorola assembler)

   if (opl > 3 && StrNCaseCmp(p+opl-3,",PC" ,3) == 0)
   {
      p = EvalOperand(p,&off,0);
      if (ForcedMode < 0) CheckOffset8(off,p); // '<' forces 8 bit
      *v = off;
      if (ForcedMode < 0 || (ForcedMode == 0 && off >= -128 && off < 128))
      {
         ql = 1;
         return (0x8c | ind);
      }
      ql = 2;
      return (0x8d | ind);
   }

   // label,PCR : offset is calculated from target address

   if (opl > 4 && StrNCaseCmp(p+opl-4,",PCR",4) == 0)
   {
      if (df) fprintf(df,"check PC relative %s\n",p);
      p = EvalOperand(p,&off,0);
      hasoff = off;                          // target address
      if (oc > 255) off = RelDist(off,pc+4); // two byte opcodes
      else          off = RelDist(off,pc+3);
      if (ForcedMode < 0 && hasoff != UNDEF) CheckOffset8(off,p); // '<' forces 8 bit
      if (ForcedMode < 0 || (ForcedMode == 0 && off >= -128 && off < 128))
      {
         ql = 1;
         *v = off;
         return (0x8c | ind);
      }
      else
      {
         ql = 2;
         *v = off-1;
         return (0x8d | ind);
      }
   }

   // offset

   hasoff = (*p != ',');
   if (hasoff)
   {
      p = EvalOperand(p,&off,0);
   }

   // zero offset (an explicit 0 with '<' or '>' is a forced 8/16 bit offset)

   if (*p == ',' && off == 0 && (!hasoff || ForcedMode == 0))
   {
      while (*(++p) == '-') ++dec;
      reg = PostIndexW(reg,p);
      while (*(++p) == '+') ++inc;
      if (reg <  0) OperandError(p);
           if (inc == 1 && dec == 0) amo = 0x00;
      else if (inc == 2 && dec == 0) amo = 0x01;
      else if (inc == 0 && dec == 1) amo = 0x02;
      else if (inc == 0 && dec == 2) amo = 0x03;
      else if (inc == 0 && dec == 0) amo = 0x04;
      else OperandError(p);
      if (*p) OperandError(p); // junk after operand
      ql = 0;                  // no address
      if (reg == 0xf)          // W register
      {
              if (amo == 4) reg = 0x8f; // ,W
         else if (amo == 1) reg = 0xcf; // ,W++
         else if (amo == 3) reg = 0xef; // ,--W
         else OperandError(p);
         if (ind) ++reg;
         return reg;
      }
      if (ind && (inc == 1 || dec == 1)) OperandError(p);
      return (0x80 | reg | ind | amo);
   }

   // constant offset

   if (*p == ',')
   {
      if (df) fprintf(df,"constant off = %x\n",off);
      *v = off;
      reg = PostIndexW(reg,++p);
      p = SkipSpace(p+1);
      if (*p) OperandError(p);

      if (reg == 0xf) // W register
      {
         if (ForcedMode < 0) ErrorExit("No 8 bit offset for W register\n",p);
         ql = 2;
         if (ind) return 0xb0;
         else     return 0xaf;
      }
      // '<' forces an 8 bit offset, '>' forces a 16 bit offset
                                             // 5 bit offset
      if (ForcedMode == 0 && off >= -16 && off < 16 && ind == 0)
      {
         ql = 0; // no following bytes
         return (reg | (off & 0x1f));
      }                                      // 8 bit offset

      if (ForcedMode < 0) CheckOffset8(off,p);
      if (ForcedMode < 0 || (ForcedMode == 0 && off >= -128 && off < 128))
      {
         ql = 1; // one following byte
         return (0x80 | reg | ind | 0x08);
      }

      // 16 bit offset

      ql = 2; // two following bytes
      return (0x80 | reg | ind | 0x09);
   }

   OperandError(p);
   return -1;
}


int ScanPushList(char *p)
{
   int i,l,v;
   char *Reg;

   if (!strcmpword(p,"ALL")) return 0xff;
   v = 0;
   while (*p)
   {
      for (i=9 ; i >= 0 ; --i) // Scan DP before D
      {
         Reg = PushList[i].Reg;
         l = strlen(Reg);
         if (df) fprintf(df,"push list [%s] <%s>\n",p,Reg);
         if (!strcmpword(p,Reg)) break;
      }
      if (i < 0) OperandError(p);
      v |= PushList[i].Val;
      p = SkipSpace(p+l);
      if (*p != ',' && *p != 0) OperandError(p);
      if (*p == ',') ++p;
      p = SkipSpace(p);
   }
   return v;
}

char *GenerateCode(char *p)
{
   int ibi = 0; // instruction byte index
   int i,l,v,relv;
   int r1,r2,qc,XIM;
   char *q;
   char *rop;   // rest of operand
   char p1,p2;  // post increment

   // initialize

   v   = UNDEF;
   pb  = -1;
   ql  =  0;

   p = SkipSpace(p);

   if (pc < 0) ErrorExit("Undefined program counter (PC)\n",p);

   // immediate data to memory AIM OIM TIM EIM

   XIM = (Mat[MneIndex].Mne[1] == 'I' && Mat[MneIndex].Mne[2] == 'M');
   if (XIM)
   {
      if (*p == '#') ++p;
      else ErrorExit("Immediate operand must start with '#'\n",p);
      p   = EvalOperand(p,&v,0);
      if (!Pass && v != UNDEF && (v < -128 || v > 255))
      {
         ErrorLine(p);
         ErrorMsg("Immediate value out of range (%d)\n",v);
         exit(1);
      }

      // make pseudo 16 bit opcode with embedded immediate value

      XIM = ((Mat[MneIndex].Opc[AM_Extended] << 8) | (v & 0xff));
      ol  = 2;
      if (*p == ',') ++p;
      else ErrorExit("Immediate value must be followed by comma\n",p);
      memmove(OpText,p,strlen(p)+1); // strip immediate value from OpText
      p = OpText;
      v = UNDEF;
   }

   // inherent instruction (no operand)

   if ((oc = Mat[MneIndex].Opc[AM_Inherent]) >= 0)
   {
      ol = il = 1 + (oc > 255); // instruction length
      ql = 0;
      if (oc == 0x1200)         // CLRX
      {
         oc = 0x8e;             // LDX #0
         v  =    0;
         ol =    1;
         ql =    2;
         il =    3;
      }
      if (oc == 0x1201)         // CLRY
      {
         oc = 0x1032;
         v  =   0x22;
         ol =      2;
         ql =      1;
         il =      3;
      }
      if (OpText[0] && CodeStyle != 1)
         ErrorExit("Instruction has no operand\n",p);
      p += strlen(p) ;          // ignore rest
   }

   // check for missing operand

   else if (OpText[0] == 0) ErrorExit("Missing operand\n",p);

   // illegal operand conditions

   else if (OpText[0] == 0x27) // apostrophe
      ErrorExit("Operand cannot start with apostrophe\n",p);

   // register address mode

   else if ((oc = Mat[MneIndex].Opc[AM_Register]) >= 0)
   {

      // push pull

      if (Mat[MneIndex].Mne[0] == 'P')
      {
         ol = 1 + (oc > 255); // instruction length
         il = ol + 1;
         pb  = ScanPushList(p);
         if ((Mat[MneIndex].Mne[3] == 'S' && (strchr(OpText,'S') || strchr(OpText,'s')))
         ||  (Mat[MneIndex].Mne[3] == 'U' && (strchr(OpText,'U') || strchr(OpText,'u'))))
            OperandError(p);
         p += strlen(p) ;          // ignore rest
      }

      // TFM

      else if (!StrnCmp(Mat[MneIndex].Mne,"TFM",3))
      {
         p1 = p2 = 0;
         ol = 1 + (oc > 255); // instruction length
         il = ol + 1;
         q = TFMRegister(OpText,&r1);
         if (*q == '+' || *q == '-') p1 = *q++;
         if (*q == ',') q++;
         else ErrorExit("Missing comma\n",p);
         q = TFMRegister(q     ,&r2);
         if (*q == '+' || *q == '-') p2 = *q++;
         q = SkipSpace(q);
         if (*q) ErrorExit("Junk after operands\n",q);
         pb = (r1 << 4) | r2;
         p += strlen(p) ;          // ignore rest

               if (p1 == '+' && p2 == '+') oc = 0x1138;
         else  if (p1 == '-' && p2 == '-') oc = 0x1139;
         else  if (p1 == '+' && p2 ==  0 ) oc = 0x113a;
         else  if (p1 ==  0  && p2 == '+') oc = 0x113b;
         else ErrorExit("Illegal increment/decrement combination\n",p);
      }

      // register register

      else
      {
         ol = 1 + (oc > 255); // instruction length
         il = ol + 1;
         q = ScanRegister(OpText,&r1);
         if (*q++ != ',') ErrorExit("comma expected\n",q);
         q = ScanRegister(q     ,&r2);
         if (*q) ErrorExit("Junk after operands\n",q);
         pb = (r1 << 4) | r2;
         p += strlen(p) ;      // line processed
      }
   }

   // relative address mode

   // BRA[20] : LBRA[16]
   // BSR[8D] : LBSR[17]
   // BHI[22] : LBHI[1022]
   // BLE[2F] : LBLE[102F]

   else if ((oc = Mat[MneIndex].Opc[AM_Relative]) >= 0)
   {
      // Default short branch
      ol = 1;
      ql = 1;
      il = 2;

      if (Optimize) // make all branches short for Optimize
      {
         if (oc >= OP_LBRN && oc <= OP_LBLE) oc &= 0xff;
         if (oc == OP_LBRA) oc = OP_BRA; // LBRA -> BRA
         if (oc == OP_LBSR) oc = OP_BSR; // LBSR -> BSR
      }
      else if (oc >= OP_LBRN  &&  oc <= OP_LBLE)
      {
         ol = 2;
         ql = 2;
         il = 4;
      }
      else if (oc == OP_LBRA || oc == OP_LBSR)
      {
         ol = 1;
         ql = 2;
         il = 3;
      }

      rop = EvalOperand(OpText,&v,0);
      if (*rop) ErrorExit("Junk after target\n",rop);
      relv = v;
      if (v != UNDEF) relv = RelDist(v,pc + il);
      else if (Pass == 1) ++Unresolved;
      if (Pass != 1 && v == UNDEF)
         ErrorExit("Branch to undefined label\n",p);

      if (relv != UNDEF && (relv < -128 || relv > 127)) // long branch
      {
         if (oc == OP_BRA || oc == OP_LBRA)
         {
            oc = OP_LBRA;
            ol = 1;
            ql = 2;
            il = 3;
         }
         else if (oc == OP_BSR || oc == OP_LBSR)
         {
            oc = OP_LBSR;
            ol = 1;
            ql = 2;
            il = 3;
         }
         else
         {
            if (oc < 256) oc += 0x1000; // long branch
            ol = 2;
            ql = 2;
            il = 4;
         }
         relv = RelDist(v,pc + il);
      }
      v = relv;
      if (ql == 1) v &= 0xff;
      else         v &= 0xffff;
      p += strlen(p) ;          // ignore rest

      if (df)
      {
         if (v == UNDEF) fprintf(df,"Unres branch %4.4x\n",pc);
         else
         {
            if (il==2) fprintf(df,"Short branch %4.4x -> %4.4x :%5d\n",pc,v,v-pc-il);
            else       fprintf(df,"Long  branch %4.4x -> %4.4x :%5d\n",pc,v,v-pc-il);
         }
      }
   }

   // immediate address mode

   else if (*p == '#')
   {
      oc = Mat[MneIndex].Opc[AM_Immediate];
      if (oc < 0)
      {
         ++ErrNum;
         ErrorLine(p);
         ErrorMsg("Illegal immediate instruction %s %s\n",Mat[MneIndex].Mne,OpText);
         exit(1);
      }
      q = IsFloatConstant(OpText+1); // LDQ #(float) constant
      if (oc == 0xcd && q)
      {
         rop = ParseFloatData(q,1);
         v = (int)(((unsigned)Operand[0] << 24) | ((unsigned)Operand[1] << 16) |
          ((unsigned)Operand[2] <<  8) |  (unsigned)Operand[3]);
      }
      else if (oc == 0xcd && IsRealConstant(OpText+1)) // LDQ #real constant
      {
         rop = ParseRealData(OpText+1,1);
         v = (int)(((unsigned)Operand[0] << 24) | ((unsigned)Operand[1] << 16) |
          ((unsigned)Operand[2] <<  8) |  (unsigned)Operand[3]);
      }
      else
      {
         rop = EvalOperand(OpText+1,&v,0);
         if (*rop) ErrorExit("Extra text after operand\n",rop);
      }
      ol = 1 + (oc > 255);
      ql = RegisterSize(MneIndex);
      if (ql == 4 && oc != 0xcd) ql = 2; // only LDQ immediate has 32 bit value
      il = ol + ql;
      if (!Pass && v == UNDEF && oc != 0xcd)
         ErrorExit("Undefined immediate value\n",p);
      if (ql == 1 && !Pass && (v < -128 || v > 255))
      {
         ErrorLine(p);
         ErrorMsg("Immediate value out of range (%d)\n",v);
         exit(1);
      }
      if (ql == 2 && !Pass && (v < -32768 || v > 0xffff))
      {
         ErrorLine(p);
         ErrorMsg("Immediate value out of range (%d)\n",v);
         exit(1);
      }
      p += strlen(p) ;          // ignore rest
   }

   // indirect indexed

   else if (OpText[0] == '[')
   {
      l = strlen(OpText);
      if (OpText[l-1] != ']') ErrorExit("Missing closing bracket ]\n",p);
      if (XIM)
      {
         oc = XIM = 0x6000 | (XIM & 0xfff);
      }
      else
      {
         oc = Mat[MneIndex].Opc[AM_Indexed];
         ol = 1 + (oc > 255);
      }
      if (oc < 0)
      {
         ++ErrNum;
         ErrorLine(p);
         ErrorMsg("Illegal instruction %s %s\n",Mat[MneIndex].Mne,OpText);
         exit(1);
      }
      if (!strchr((XIM ? p : OpText)+1,',')) // indirect address
      {
         p = EvalOperand((XIM ? p : OpText)+1,&v,0);
         if (*SkipSpace(p) != ']') ErrorExit("Junk after operand\n",p);
         pb = 0x9f;
         ql = 2;
         il = ol + 3;
         if (df) fprintf(df,"Indirect oc=%4.4x ol=%d ql=%d il=%d\n",oc,ol,ql,il);
      }
      else
      {
         pb = SetPostByte(XIM ? p : OpText,&v) | 0x10;
         ol = 1 + (oc > 255); // opcode length
         il = ol + 1 + ql;    // opcode + postbyte + address
      }
   }

   // register - direct page bit operation

   else if (Mat[MneIndex].Opc[AM_Direct] >= 0x1130 &&
            Mat[MneIndex].Opc[AM_Direct] <= 0x1137 && strchr(p,','))
   {
      int rbit;  // register bit in dot form

      if (df) fprintf(df,"Check bit op <%s>\n",p);
      oc = Mat[MneIndex].Opc[AM_Direct];
      if (oc < 0)
      {
         ++ErrNum;
         ErrorLine(p);
         ErrorMsg("Illegal bit operation %s %s\n",Mat[MneIndex].Mne,OpText);
         exit(1);
      }
      // comma form: OP r,sBit,dBit,addr (Hitachi / Atkinson / CCASM)
      // the bit numbers are copied into the postbyte in the given order:
      // RR SSS DDD - for STBT the source bit is the register bit

      {
         char *r = SkipSpace(p);
         int rl = 0, rc = -1;
              if (!StrNCaseCmp(r,"CC",2)) { rc = 0; rl = 2; }
         else if (toupper((unsigned char)*r) == 'A') { rc = 1; rl = 1; }
         else if (toupper((unsigned char)*r) == 'B') { rc = 2; rl = 1; }
         if (rc >= 0 && *SkipSpace(r+rl) == ',')
         {
            int b[2], k;
            p = SkipSpace(r+rl) + 1;
            for (k=0 ; k < 2 ; ++k)
            {
               p = EvalOperand(p,&b[k],0);
               p = SkipSpace(p);
               if (*p != ',') ErrorExit("Bit operation needs 4 operands: r,sBit,dBit,addr\n",p);
               ++p;
               if (b[k] == UNDEF)
               {
                  if (!Pass) ErrorExit("Undefined bit number\n",p);
                  b[k] = 0;
               }
               if (b[k] < 0 || b[k] > 7)
               {
                  ++ErrNum;
                  ErrorLine(p);
                  ErrorMsg("Illegal bit# %d\n",b[k]);
                  exit(1);
               }
            }
            p = EvalOperand(p,&v,0);
            if (*SkipSpace(p)) ErrorExit("Junk after address\n",p);
            if (v != UNDEF && (v < 0 || v > 255))
            {
               ++ErrNum;
               ErrorLine(p);
               ErrorMsg("Illegal address %d\n",v);
               exit(1);
            }
            pb = (rc << 6) | (b[0] << 3) | b[1];
            ol = 2;
            ql = 1;
            il = 4;
            goto BitOpDone;
         }
      }

      pb = 0xc0; // invalid
      if (!StrNCaseCmp(p,"CC.",3))
      {
         pb = 0x00;
         p += 3;
      }
      else if (!StrNCaseCmp(p,"A.",2))
      {
         pb = 0x40;
         p += 2;
      }
      else if (!StrNCaseCmp(p,"B.",2))
      {
         pb = 0x80;
         p += 2;
      }
      else
      {
         ++ErrNum;
         ErrorLine(p);
         ErrorMsg("Illegal register in bit operation %s %s\n",Mat[MneIndex].Mne,OpText);
         exit(1);
      }
      i = *p++ - '0';
      if (i < 0 || i > 7)
      {
         ++ErrNum;
         ErrorLine(p);
         ErrorMsg("Illegal bit# %d\n",i);
         exit(1);
      }
      rbit = i; // register bit
      p = strchr(p,','); // skip after comma
      q = strrchr(p,'.'); // search bit field
      if (!p || !q) ErrorExit("Illegal syntax in bit operand\n",p);
      *q = 0; // separate bit number from address
      p = EvalOperand(p+1,&v,0);
      if (*SkipSpace(p)) ErrorExit("Junk after address\n",p);
      if (q[1] == 0 || q[2] != 0) ErrorExit("Illegal syntax in bit operand\n",q+1);
      if (v != UNDEF && (v < 0 || v > 255))
      {
         ++ErrNum;
         ErrorLine(p);
         ErrorMsg("Illegal address %d\n",v);
         exit(1);
      }
      i = q[1] - '0';
      if (i < 0 || i > 7)
      {
         ++ErrNum;
         ErrorLine(p);
         ErrorMsg("Illegal bit# %d\n",i);
         exit(1);
      }
      // postbyte RR SSS DDD: STBT stores the register bit (source)
      // into the memory bit (destination), all other operations use
      // the memory bit as source and the register bit as destination

      if (oc == 0x1137) pb |= (rbit << 3) | i;
      else              pb |= (i << 3) | rbit;
      ol = 2;
      ql = 1;
      il = 4;
BitOpDone:;
   }

   // indexed address mode

   else if (strchr(p,','))
   {
      if (XIM)
      {
         oc = XIM = 0x6000 | (XIM & 0xfff);
      }
      else oc = Mat[MneIndex].Opc[AM_Indexed];
      if (df) fprintf(df,"indexed am oc = %4.4x\n",oc);
      if (oc < 0)
      {
         ++ErrNum;
         ErrorLine(p);
         ErrorMsg("Illegal indexed instruction %s %s\n",Mat[MneIndex].Mne,OpText);
         exit(1);
      }
      pb = SetPostByte(p,&v);

      ol = 1 + (oc > 255); // opcode length
      il = ol + 1 + ql;    // opcode + postbyte + address
   }

   // all other

   else
   {
      p = EvalOperand(p,&v,0);
      if (*p) ErrorExit("Junk after operand\n",p);
      if (XIM)
      {
         // start with extended mode, the code below switches to
         // direct mode (XIM & 0xfff) if the address is in the direct page

         oc = XIM;
         if (df) fprintf(df,"XIM oc = %4.4x  v = %4.4x\n",oc,v);
      }

      // extended address mode

      if (!XIM) oc = Mat[MneIndex].Opc[AM_Extended];
      if (oc >= 0)
      {
         // assume extended mode

         ol = 1 + (oc > 255); // opcode  length
         ql = 2;              // operand length
         il = ol + 2;         // instruction length

         // direct address mode

         if (ForcedMode <= 0) // not forced extended
         {
            if (XIM) qc = oc & 0xfff;
            else     qc = Mat[MneIndex].Opc[AM_Direct];

            if (qc >= 0 && (ForcedMode < 0 ||
               (v != UNDEF && (v >> 8) == DP)))
            {
               oc = qc;
               v &= 0xff;
               ql = 1;
               il = ol + 1;
            }
         }

         if (Optimize && ForcedMode <= 0) // '>' forces extended JMP/JSR
         {
            // replace short JMP with BRA

            if (oc == OP_JMP_E && v != UNDEF)
            {
               relv = RelDist(v,pc + 2);
               if (relv >= -128 && relv <= 127) // short branch
               {
                  oc = OP_BRA;
                  ol = 1;
                  ql = 1;
                  il = 2;
                  v = relv & 0xff;;
               }
            }

            // replace short JSR with BSR

            if (oc == OP_JSR_E && v != UNDEF)
            {
               relv = RelDist(v,pc + 2);
               if (relv >= -128 && relv <= 127) // short branch
               {
                  oc = OP_BSR;
                  ol = 1;
                  ql = 1;
                  il = 2;
                  v = relv & 0xff;;
               }
            }
         }

         p += strlen(p) ;          // ignore rest
      }
      else
      {
         ++ErrNum;
         ErrorLine(p);
         ErrorMsg("Illegal instruction %s %s\n",Mat[MneIndex].Mne,OpText);
         exit(1);
      }
   }


   if (!Pass)
   {
      if (v == UNDEF && ql > 0) ErrorExit("Use of an undefined label\n",p);

      // insert binary code

      if (oc > 255) // two byte opcode
      {
         PutWord(pc,oc);
         ibi = 2;
      }
      else
      {
         PutByte(pc,oc);
         ibi = 1;
      }

      if (pb >= 0) // post byte
      {
         PutByte(pc+ibi++,pb);
      }

      if (ql == 4) // 32 bit value
      {
         PutByte(pc+ibi++,v >> 24);
         PutByte(pc+ibi++,v >> 16);
         PutByte(pc+ibi++,v >>  8);
         PutByte(pc+ibi++,v      );;
      }

      else if (ql == 2) // 16 bit value
      {
         if (v > 0xffff || v < -32768)
            ErrorExit("16 bit address/value out of range\n",p);
         PutWord(pc+ibi,v);
      }

      else if (ql == 1) //  8 bit value
      {
         if (v >= 0xff00 && v <= 0xffff) v &= 0xff;
         if ((v-(DP<<8)) < 256 && (v-(DP<<8)) >= -128) v -= DP<<8;
         if (v > 255 || v < -128)
            ErrorExit("8 bit address/value out of range\n",p);
         PutByte(pc+ibi,v);
      }

      if (ListOn)
      {
         PrintPC();
         PrintOC(v);
         fprintf(lf," %s",Line);
      }
   }

   if (il < 1 || il > 5)
   {
      ++ErrNum;
      ErrorMsg("Wrong instruction length = %d\n",il);
      il = 1;
   }

   if (pc+il > 0x10000)
   {
      if (!Pass) ErrorExit("Program counter exceeds 64 KB\n",p);
   }
   else pc += il;
   return p;
}

// check for duplicates in argment list

void CheckArguments(char *args, int ptr[], int nargs)
{
   int i,j;

   for (i=0   ; i < nargs ; ++i)
   for (j=i+1 ; j < nargs ; ++j)
   {
      if (!strcmp(args+ptr[i],args+ptr[j]))
         ErrorExit("Duplicate macro parameter\n",args+ptr[i]);
   }
}


// ***********
// ExtractArgs
// ***********

int ExtractArgs(char *p, char args[])
{
   int l,inquo,inapo;

   l          = 0; // length of trimmed operand
   inquo      = 0; // inside quotes
   inapo      = 0; // inside apostrophes
   args[0]  = 0; // empty operand text

   p = SkipSpace(p);  // text after macro name
   if (!*p) return l; // null args
   if (!NeedChar(p,'(')) ErrorExit("Missing ( in macro arguments\n",p);
   p = SkipSpace(p+1);

   while (*p && l < ML-1)
   {
      if (*p == '"'  && inapo == 0) inquo = !inquo;
      if (*p == '\'' && inquo == 0) inapo = !inapo;
      if (*p == ';'  && inquo == 0 && inapo == 0) break;
      args[l++] = *p++;
   }
   while (l && isspace(args[l-1])) args[--l] = 0;
   if (!l || args[l-1] != ')') ErrorExit("Missing ) in macro arguments\n",p);
   args[--l] = 0; // end marker
   while (l && isspace(args[l-1])) args[--l] = 0;
   return l;
}
// *************
// ScanArguments
// *************

// for nargs == MAXARGS+1 this is a recording call
// otherwise it's an expansion call

int ScanArguments(char *p, char *args, int ptr[], int nargs)
{
   int l,n;
   char sym[ML];
   char mal[ML];
   char *q;

   n = 0;
   ptr[0] = 0;
   l = ExtractArgs(p,mal);
   q = mal;
   while (*q)
   {
      if (nargs == MAXARGS+1) q = GetSymbol(q,sym);    // dummy   parameter
      else                    q = GetMacroArg(q,sym);  // current parameter
      l = strlen(sym);
      if (!l) ErrorExit("Missing macro parameter\n",p);
      if (l) memmove(args+ptr[n],sym,l+1);
      else   args[ptr[n]] = 0;
      ++n;
      if (n > nargs+1 || n > MAXARGS) ErrorExit("Too many macro parameter\n",p);
      ptr[n] = ptr[n-1] + l + 1;
      if (*q)
      {
         q = SkipSpace(q);
         if (NeedChar(q,',')) ++q;
         else ErrorExit("comma expected\n",q);
         q = SkipSpace(q);
         if (!*q) ErrorExit("Missing parameter\n",p);
      }
   }
   return n;
}

void MacroInfo(int n)
{
   printf("-----------------\n");
   printf("Name: %s\n",Mac[n].Name);
   printf("Args: %d\n",Mac[n].Narg);
   printf("Cola: %d\n",Mac[n].Cola);
   printf("Body: <<<%s>>>\n",Mac[n].Body);
   printf("-----------------\n");
}

// ***********
// RecordMacro
// ***********

void RecordMacro(char *p)
{
   char Macro[ML];
   int i,j,l,al,an,bl;
   int ap[MAXARGS+1];
   char args[ML];
   char Buf[ML+ML+2];
   char *b;
   char *at;
   char *pe = p;  // for error messages

   if (Macros > MAXMAC -2)
   {
      ++ErrNum;
      ErrorMsg("Too many macros (> %d)\n",MAXMAC);
      exit(1);
   }

   bl = 1;

   p = NextSymbol(p,Macro);
   if (Macro[0] == 0) ErrorExit("Macro syntax error c\n",pe);
   l = strlen(Macro);
   if (l == 0) ErrorExit("Unnamed macro\n",pe);
   p = SkipSpace(p);
   if (IsInstruction(Macro) >= 0 || IsPseudo(Macro) >= 0 || IsKeyword(Macro))
      ErrorExit("Macro name is reserved\n",pe);

   an = 0;
   if (*p)
   {
      an = ScanArguments(p,args,ap,MAXARGS+1);
      CheckArguments(args,ap,an);
   }

   j = MacroIndex(Macro);
   if (j < 0)  // create new entry in macro table
   {
      j = Macros;
      Mac[j].Name = (char *)StrNDup(Macro,l);
      Mac[j].Narg = an;
      GetLine(sf);
      while (!feof(sf) && !StrCaseStr(Line,"ENDM"))
      {
         if (StrCaseStr(Line,"MACRO")) ErrorExit("Illegal MACRO nesting\n",Line);
         ++LiNo;
         l = strlen(Line);
         p = strchr(Line,CHAMAC);
         if (p) ErrorExit("Illegal character ` in macro declaration\n",p);

         // parse line and substitute arguments

         p = Line;
         b = Buf;
         while (*p)
         {
            for (i=0 ; i < an ; ++i)
            {
               at = args + ap[i];
               al = strlen(at);
               if (al && !StrnCmp(p,at,al)
               && (p == Line || !isym(*(p-1)))
               && !isym(*(p+al)))
               {
                  *b++ = CHAMAC;
                  *b++ = '0' + i;
                  p += al;
                  break;
               }
            }
            if (i == an) *b++ = *p++;
         }
         *b++ = '\n';
         *b = 0;

         l = strlen(Buf);
         if (bl == 1)
         {
            bl = l+1;
            Mac[j].Body = (char *)StrNDup(Buf,l);
         }
         else
         {
            bl += l;
            Mac[j].Body = (char *)ReallocOrDie(Mac[j].Body,bl);
            strcat(Mac[j].Body,Buf);
         }
         GetLine(sf);
         if (feof(sf)) ErrorExit("Missing ENDM in macro definition\n",NULL);
      }
      Macros++;
   }
   else  // Skip macro
   {
      if (Pass == 1) ErrorExit("Duplicate macro declaration\n",pe);
      if (!Pass) PrintLiNo();
      ++LiNo;
      if (ListOn && !Pass) fprintf(lf,"            %s\n",Line);
      do
      {
         GetLine(sf);
         if (!Pass)
         {
            PrintLiNo();
            if (ListOn) fprintf(lf,"            %s\n",Line);
            if (pf) fprintf(pf,"%s\n",Line);
         }
         ++LiNo;
      } while (!feof(sf) && !StrCaseStr(Line,"ENDM"));
      LiNo-=2;
   }
   // MacroInfo(j);
   ++LiNo;
}


int ExpandMacro(char *m)
{
   int j,an;
   char *p;
   char Macro[ML];

   j = MacroIndex(m);
   if (j < 0) return j;

   p = NextSymbol(m,Macro);
   p = SkipSpace(p);
   // arguments are stored per nesting level, so that a nested macro call
   // does not overwrite the arguments of the calling macro

   if (MacLev >= MACLEV-1) ErrorExit("Too many nested macros\n",Line);
   an = 0;
   if (*p) an = ScanArguments(p,MacArgs[MacLev+1],ArgPtr[MacLev+1],Mac[j].Narg);

   if (an != Mac[j].Narg)
   {
      ++ErrNum;
      ErrorMsg("Wrong # of arguments in [%s] called (%d) defined (%d)\n",
            Macro,an,Mac[j].Narg);
      exit(1);
   }

   if (Mac[j].Body) // ignore empty macros
   {
      ++MacLev;
      MacPtr[MacLev] = Mac[j].Body;
   }

   if (!Pass)
   {
      Mac[j].Cola = m - Line;
      PrintLine();
   }
   return j;
}


// The expanded line is limited to ML-1 characters, the same limit
// that GetLine applies to source lines. Longer lines would overflow
// Line[] and the operand buffers (OpText, ...) during parsing.

void NextMacLine(char *w)
{
   int i,l;
   char *r;
   char Buf[ML];

   // do not count macro expansion lines

   --LiNo;

   // check for end of macro body

   while (MacLev > 0 && *MacPtr[MacLev] == 0) --MacLev;

   l = 0;
   if (MacPtr[MacLev] && *MacPtr[MacLev])
   {
      while (*MacPtr[MacLev] &&
             *MacPtr[MacLev] != '\n')
      {
         if (*MacPtr[MacLev] == CHAMAC)
         {
            i = *(++MacPtr[MacLev]) - '0';
            r = MacArgs[MacLev] + ArgPtr[MacLev][i];
            while (*r)
            {
               if (l >= ML-1) ErrorExit("Expanded macro line too long\n",NULL);
               Buf[l++] = *r++;
            }
            ++MacPtr[MacLev];
         }
         else
         {
            if (l >= ML-1) ErrorExit("Expanded macro line too long\n",NULL);
            Buf[l++] = *MacPtr[MacLev]++;
         }
      }
      if (*MacPtr[MacLev] == '\n') ++MacPtr[MacLev];
   }
   Buf[l] = 0;
   strcpy(w,Buf);
}


void ParseLine(char *cp)
{
   int i,l,v,m;
   char *start;

   am = -1;
   oc = -1;
   MneIndex = -1;               // no mnemonic found yet in this line
   Label[0] = 0;
   OpText[0] = 0;
   Comment[0] = 0;
   cp = SkipHexCode(cp);        // Skip disassembly
   cp = SkipSpace(cp);          // Skip leading blanks
   start = cp;                  // Remember start of line
   if (df && *cp) fprintf(df,"%5d %4.4x Parse[%d]:%s\n",LiNo,pc&0xffff,Pass,cp);
   if (CheckCondition(cp)) return;
   if (Skipping)
   {
      PrintLiNo();
      if (ListOn && !Pass) fprintf(lf,"SKIP          %s\n",Line);
      if (df)         fprintf(df,"%5d SKIP          %s\n",LiNo,Line);
      return;
   }
   if (pf && !Pass && !MacLev)
   {
       fprintf(pf,"%s\n",Line); // write to preprocessed file
   }
   if (strncmp(cp,"/*",2) == 0 || strncmp(cp,"\\*",2) == 0) // SDDRIVE comment style
   {
      CodeStyle = 1;
      if (!Pass) PrintLine();
      return;
   }
   if (*cp == 0)  // Empty
   {
      if (ListOn && !Pass)
      {
          PrintLiNo();
          fputc('\n',lf);
      }
      return;
   }
   if (*cp == ';')  // comment only
   {
      PrintLine();
      return;
   }

   if (*cp == '*')  // comment or setting of PC ?
   {
      if (!NeedChar(cp+1,'='))
      {
         PrintLine();  // no "* =" syntax
         return;
      }
   }

   // reject local label + ++ - -- etc.

   if (*cp == '-' || *cp == '+')
   {
      ErrorExit("No support for labels + ++ - --\n",cp);
   }

   cp = CheckPseudo(cp);
   if (!cp) return;      // Pseudo Op successfull processed

   if (!StrNCaseCmp(cp,"MACRO ",6))     // MACRO definition
   {
      RecordMacro(cp+6);
      return;
   }

   if (*cp == '.' || *cp == '_' || isalpha(*cp)) // Label or mnemonic
   {
      if ((MneIndex = IsInstruction(cp)) < 0)
      {
         if (DimOp < (int)DIMOP_6309)       // 6309 mnemonic while CPU = 6809 ?
         {
            for (i = DimOp ; i < (int)DIMOP_6309 ; ++i)
            {
               l = strlen(Mat[i].Mne);
               if (!StrNCaseCmp(cp,Mat[i].Mne,l) && !isym(cp[l]))
                  ErrorExit("6309 instruction not allowed with CPU = 6809\n",cp);
            }
         }
         m = ExpandMacro(cp);
         if (m < 0) // not a macro
         {
            if (cp == start) cp = DefineLabel(cp,&v,' ');
            else
            {
               if (StrKey(cp,"SET") || StrKey(cp,"ENUM") ||
                   StrKey(cp,"EQU") || strchr(cp,'='))
                  cp = DefineLabel(cp,&v,'C');
            }
            cp = SkipSpace(cp);         // Skip leading blanks
            if (*cp) m = ExpandMacro(cp);   // Macro after label
            if (m >= 0) cp += strlen(cp);         // advance to EOL
         }
         else cp += strlen(cp);         // advance to EOL
         if (m < 0 && (*cp == 0 || *cp == ';')) // no code or data
         {
            PrintLiNo();
            if (ListOn && !Pass)
               fprintf(lf,"%4.4x              %s\n",v&0xffff,Line);
            return;
         }
      }
   }
   if (ForcedEnd)  return;
   if (*cp ==  0 ) return;             // No code
   if (*cp == ';') return;             // No code
   if (*cp == '&') { cp = SetBSS(cp+1); return; }    // Set BSS counter
   if (*cp == '*') { cp = SetPC(cp+1) ; return; }    // Set PC
   cp = CheckPseudo(cp);
   if (!cp) return;      // Pseudo Op successfull processed
   if (MneIndex < 0) MneIndex = IsInstruction(cp); // Check for mnemonic after label
   if (MneIndex >= 0)
   {
      ExtractOpText(cp+strlen(Mat[MneIndex].Mne));
      cp += strlen(cp);
      GenerateCode(OpText);
   }
   if (ListOn && !Pass) fprintf(lf,"\n");
   if (*cp == 0 || *cp == ';' || *cp == '*') return; // end of code

   ErrorExit("Syntax error\n",cp);
}

void Phase1Listing(void)
{
   fprintf(df,"%5d %4.4x",LiNo,pc);
   if (Label[0]) fprintf(df,"  Label:[%s]{%4.4x}",Label,lab[LabelIndex(Label)].Address);
   if (Comment[0]) fprintf(df,"  %s",Comment);
   fprintf(df,"\n");
}


int CloseInclude(void)
{
   const char *msg = "Close INCLUDE file";

   PrintLiNo();
   if (!Pass)
   {
      if (ListOn) fprintf(lf,";                       closed INCLUDE file %s\n",
            IncludeStack[IncludeLevel].Src);
      if (ferror(lf)) AssertFileOp(NULL, msg);
   }
   if (fclose(sf)) AssertFileOp(NULL, msg);
   free(IncludeStack[IncludeLevel].Src);
   sf = IncludeStack[--IncludeLevel].fp;
   LiNo = IncludeStack[IncludeLevel].LiNo;
   GetLine(sf);
   ForcedEnd = 0;
   return feof(sf);
}

// **************
// ResetPassState
// **************

// Settings changed by the source code (ORG, SETDP, CASE, CPU, ...)
// must not leak from the end of one pass into the start of the next one.

void ResetPassState(void)
{
   pc          =   -1;
   bss         =   -1;
   EnumValue   =   -1;
   ForcedEnd   =    0;
   MacLev      =    0;
   DP          =    0;
   CPU         = 6309;           // default CPU at the start of every pass
   DimOp       = DIMOP_6309;
   RegisterNames = Register_6309;
   IgnoreCase  = OptIgnoreCase;
   CodeStyle   = OptCodeStyle;
   Scope[0]    =    0;
   ModuleStart =    0;
}

void Phase1(void)
{
   int Eof;

   ResetPassState();
   Changes   = 0;
   LiNo      = 0;
   TotalLiNo = 0;

   rewind(sf);
   GetLine(sf);
   Eof = feof(sf);
   while (!Eof || IncludeLevel > 0)
   {
      ++LiNo; ++TotalLiNo;
      ParseLine(Line);
      if (MacLev)
      {
         NextMacLine(Line);
      }
      else
      {
         GetLine(sf);
      }
      Eof = feof(sf) || ForcedEnd;;
      if (Eof && IncludeLevel > 0) Eof = CloseInclude();
   }
}


void Phase2(void)
{
   int Eof;

   ResetPassState();
   ListOn    =    1;

   if (IfLevel)
   {
      printf("\n*** Error in conditional assembly ***\n");
      if (IfLevel == 1)
         printf("*** an #endif statement is missing\n");
      else
         printf("*** %d #endif statements are missing\n",IfLevel);
      exit(1);
   }
   rewind(sf);
   LiNo = 0; TotalLiNo = 0;
   GetLine(sf);
   Eof = feof(sf);
   while (!Eof || IncludeLevel > 0)
   {
      ++LiNo; ++TotalLiNo;
      ParseLine(Line);
      if (MacLev)
      {
         NextMacLine(Line);
         ListOn = MacList;
      }
      else
      {
         GetLine(sf);
         ListOn = ListGlobal;
      }
      Eof = feof(sf) || ForcedEnd;
      if (Eof && IncludeLevel > 0) Eof = CloseInclude();
      if (GenEnd < pc) GenEnd = pc; // Remember highest assenble address
      if (ErrNum >= ERRMAX)
      {
         printf("\n*** Error count reached maximum of %d ***\n",ErrNum);
         printf("Assembly stopped\n");
         return;
      }
   }
}


void ListSymbols(FILE *lf, int n, int lb, int ub)
{
   int i,j,l;
   char A;

   if (!ListOn) return;
   for (i=0 ; i < n && i < Labels; ++i)
   if (lab[i].Address >= lb && lab[i].Address <= ub)
   {
      fprintf(lf,"%-30.30s $%4.4x",lab[i].Name,lab[i].Address);
      if (lab[i].Locked) fprintf(lf," L");
      else               fprintf(lf,"  ");
      for (j=0 ; j <= lab[i].NumRef ; ++j)
      {
         if (j > 0 && (j % 5) == 0)
         fprintf(lf,"\n                                    ");
         fprintf(lf,"%6d",lab[i].Ref[j]);
         l = lab[i].Att[j];
         if (l == LDEF || l == LBSS || l == LPOS) A = 'D';
         else  A = ' ';
         if ((A != ' ' || (j % 5) != 4) && j != lab[i].NumRef)
            fprintf(lf,"%c",A);
      }
      fprintf(lf,"\n");
   }
}


void PrintSymbols(void)
{
   for (int i=0 ; i < Labels; ++i)
   {
      if (lab[i].Type == 0) lab[i].Type = ' ';
      fprintf(yf,"%c %4.4x %s\n",lab[i].Type,
              lab[i].Address&0xffff,lab[i].Name);
   }
}


void ListUndefinedSymbols(void)
{
   int i;

   for (i=0 ; i < Labels ; ++i)
   {
      if (lab[i].Address == UNDEF)
      {
         printf("* Undefined   : %-25.25s *\n",lab[i].Name);
         ++ErrNum;
      }
   }
}

int CmpAddress( const void *arg1, const void *arg2 )
{
   struct LabelStruct *Label1;
   struct LabelStruct *Label2;

   Label1 = (struct LabelStruct *) arg1;
   Label2 = (struct LabelStruct *) arg2;

   if (Label1->Address == Label2->Address) return 0;
   if (Label1->Address  > Label2->Address) return 1;
   return -1;
}


int CmpRefs( const void *arg1, const void *arg2 )
{
   struct LabelStruct *Label1;
   struct LabelStruct *Label2;

   Label1 = (struct LabelStruct *) arg1;
   Label2 = (struct LabelStruct *) arg2;

   if (Label1->NumRef == Label2->NumRef)
   {
      if (Label1->Address < Label2->Address) return  1;
      if (Label1->Address > Label2->Address) return -1;
      return 0;
   }
   if (Label1->NumRef  < Label2->NumRef) return 1;
   return -1;
}

void WriteBinaryFormat(int i)
{
    unsigned char lo,hi;
    FILE *bf;
    const char *msg = "Write binary";

    if (df) fprintf(df,"Storing $%4.4x - $%4.4x <%s>,%d\n",
                    SFA[i],SFA[i]+SFL[i],SFF[i],SFE[i]);
    bf = AssertFileOp(fopen(SFF[i],"wb"), msg);
    if (SFE[i] > -1)
    {
       lo = SFA[i] & 0xff;
       hi = SFA[i]  >>  8;
       if (fwrite(&hi,1,1,bf) < 1) AssertFileOp(NULL, msg);
       if (fwrite(&lo,1,1,bf) < 1) AssertFileOp(NULL, msg);
    }
    if (fwrite(ROM+SFA[i],1,SFL[i],bf) < (size_t)SFL[i]) AssertFileOp(NULL, msg);
    if (fclose(bf)) AssertFileOp(NULL, msg);
}

int Checksum(int start, int n)
{
   int sum = 0;
   int i;
   for (i=start ; i < start+n-1 ; i+=2)
      sum += (ROM[i] << 8) | ROM[i+1];
   return sum & 0xffff;
}

void WriteSparrowFormat(int i)
{
    int Start,Length,Check;
    unsigned char Head[8];
    FILE *bf;
    const char *msg = "Write Sparrow binary";

    Start  = SFA[i];
    Length = SFL[i];
    Check  = Checksum(Start,Length);

    if (df) fprintf(df,"Storing $%4.4x - $%4.4x <%s>\n",
                    Start,Start+Length-1,SFF[i]);
    Head[0] = 'S';
    Head[1] =  Start  >> 16;
    Head[2] = (Start  >>  8) & 0xff;
    Head[3] = (Start       ) & 0xff;
    Head[4] = Length  >>  8;
    Head[5] = Length  & 0xff;
    Head[6] = Check   >>  8;
    Head[7] = Check   & 0xff;

    bf = AssertFileOp(fopen(SFF[i],"wb"), msg);
    if (fwrite(Head,1,8,bf) < 8) AssertFileOp(NULL, msg);
    if (fwrite(ROM+Start,1,Length,bf) < (size_t)Length) AssertFileOp(NULL, msg);
    if (fclose(bf)) AssertFileOp(NULL, msg);
}

void WriteS19Line(FILE *bf, const char *RecordType, int PayloadSize, int Address, unsigned char *Data)
{
   int i,Checksum;
   const char *msg = "Write S19 record";

   fprintf(bf, "%s", RecordType);
   // 3 extra bytes for address and checksum
   Checksum = PayloadSize + 3 + (Address & 0xff) + (Address >> 8);
   fprintf(bf, "%02X%04X", PayloadSize + 3, Address);
   if (ferror(bf)) AssertFileOp(NULL, msg);
   for (i=0; i < PayloadSize; ++i)
   {
      fprintf(bf, "%02X", Data[i]);
      if (ferror(bf)) AssertFileOp(NULL, msg);
      Checksum += Data[i];
   }
   // Force CR LF line endings for ancient EPROM programmers
   fprintf(bf, "%02X\r\n", ~Checksum & 0xff);
   if (ferror(bf)) AssertFileOp(NULL, msg);
}

void WriteS19Format(int i)
{
    unsigned char buf[80];
    FILE *bf;
    char *filename, *ExtPtr;
    int UnwrittenBytes,Addr,BytesInThisLine;
    const char *msg = "Write S19 file";

    filename = (char *)MallocOrDie(strlen(SFF[i]) + 5);
    strcpy(filename,SFF[i]);
    ExtPtr = strrchr(filename, '.');
    if (!ExtPtr)
    {
       ExtPtr = filename + strlen(filename);
       memmove(ExtPtr, ".S19",5);
    }
    if (df)
    {
       fprintf(df,"Storing $%4.4x - $%4.4x <%s>\n",
                    SFA[i],SFA[i]+SFL[i],filename);
       if (ferror(df)) AssertFileOp(NULL, msg);
    }
    bf = AssertFileOp(fopen(filename, "wb"), msg);
    free(filename);

    // Write a S0 header which the TTL pseudo op should define
    memmove((char *)buf,"Bit Shift Assembler",20);
    WriteS19Line(bf, "S0", strlen((char *)buf), 0, buf);

    SFR[i] = 0;
    UnwrittenBytes = SFL[i];
    Addr = SFA[i];
    while (UnwrittenBytes > 0)
    {
       BytesInThisLine = UnwrittenBytes < 32 ? UnwrittenBytes : 32;
       WriteS19Line(bf, "S1", BytesInThisLine, Addr, &ROM[Addr]);
       ++SFR[i];
       Addr += BytesInThisLine;
       UnwrittenBytes -= BytesInThisLine;
    }

    WriteS19Line(bf, "S5", 0, SFR[i], NULL);

    if (SFE[i] > -1) WriteS19Line(bf, "S9", 0, SFE[i], NULL);
    if (fclose(bf)) AssertFileOp(NULL, msg);
}

void WriteBinaries(void)
{
   int i;

   for (i=0 ; i < StoreCount ; ++i)
   {
           if (SFT[i] == SRECORD) WriteS19Format(i);
      else if (SFT[i] == SPARROW) WriteSparrowFormat(i);
      else                        WriteBinaryFormat(i);
   }
}

const char *StatOn  = " * ";
const char *StatOff = "   ";

const char *Stat(int o)
{
   if (o) return StatOn ;
   else   return StatOff;
}

void usage(void)
{
   printf("\n");
   printf("*******************************************\n");
   printf("* Bit Shift Assembler 13-Dec-2026         *\n");
   printf("* Today is            %s         *\n",datebuffer);
   printf("*******************************************\n");

   printf("Usage: bs9 [options] <source>\n");
   printf("Options:\n");
   printf("   -d print details in file <Debug.lst>\n");
   printf("   -D Define symbol: -Dname (value 1) or -Dname=value\n");
   printf("   -i ignore case in symbols\n");
   printf("   -I include path\n");
   printf("   -h display this usage\n");
   printf("   -l preset value for memory\n");
   printf("   -m Motorola codestyle: blank = field separator\n");
   printf("   -n include line numbers in listing\n");
   printf("   -o do NOT optimize long branches and jumps\n");
   printf("   -p print preprocessed source\n");
   printf("   -q quiet mode\n");
   printf("   -x assemble listing file - skip hex in front\n");
   exit(1);
}

void DefineIncludePath(char *path)
{
   size_t l = strlen(path);

   if (strlen(Ipa)) ErrorExit("Only one include path\n",NULL);
   if (l == 0 || l >= FNSIZE-1)
   {
      fprintf(stderr, "Illegal include path\n");
      exit(1);
   }
   strcpy(Ipa,path);
   if (Ipa[l-1] != '/') strcat(Ipa,"/");
}

// Parse a plain byte value: decimal, 0xNN or $NN.
// No white space, sign, quotes or other text. Returns 1 if valid.

int ParseByteValue(const char *s, int *val)
{
   char *end;
   long v;
   int base = 10;

   if (s[0] == '$')                                   { base = 16; ++s; }
   else if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) { base = 16; s += 2; }
   if (!(base == 16 ? isxdigit((unsigned char)s[0]) : isdigit((unsigned char)s[0])))
      return 0;
   errno = 0;
   v = strtol(s,&end,base);
   if (errno || *end || v < 0 || v > 0xff) return 0;
   *val = (int)v;
   return 1;
}

int main(int argc, char *argv[])
{
   int ic,l,v;
   char *argsrc = NULL; // argument filename;
   time_t rawtime;
   struct tm * timeinfo;

   time (&rawtime);
   timeinfo = localtime (&rawtime);
   strftime (datebuffer,80,"%e-%b-%Y",timeinfo);

   for (ic=1 ; ic < argc ; ++ic)
   {
           if (!strcmp(argv[ic],"-x")) SkipHex    = 1;
      else if (!strcmp(argv[ic],"-d")) Debug      = 1;
      else if (!strcmp(argv[ic],"-i")) IgnoreCase = 1;
      else if (!strcmp(argv[ic],"-m")) CodeStyle  = 1;
      else if (!strcmp(argv[ic],"-n")) WithLiNo   = 1;
      else if (!strcmp(argv[ic],"-o")) Optimize   = 0;
      else if (!strcmp(argv[ic],"-y")) Symbols    = 1;
      else if (!strcmp(argv[ic],"-p")) Preprocess = 1;
      else if (!strcmp(argv[ic],"-q")) Quiet      = 1;
      else if (!strncmp(argv[ic],"-I",2))
      {
         if (strlen(argv[ic]) > 2)
         {
            DefineIncludePath(argv[ic]+2);
         }
         else
         {
            if (++ic == argc)
            {
               fprintf(stderr, "Missing value for -I\n");
               exit(1);
            }
            DefineIncludePath(argv[ic]);
         }
      }
      else if (!strncmp(argv[ic],"-D",2))
      {
         // -Dname defines name = 1, -Dname=value defines name = value
         char def[ML];
         char *a = argv[ic]+2;

         if (!*a) // value in next argument: -D name[=value]
         {
            if (++ic == argc)
            {
               fprintf(stderr, "Missing value for -D\n");
               exit(1);
            }
            a = argv[ic];
         }
         if (strlen(a) >= ML-3 || !(*a == '_' || isalpha((unsigned char)*a)))
         {
            fprintf(stderr, "Illegal symbol in -D %s\n",a);
            exit(1);
         }
         if (strchr(a,'='))
         {
            if (!*(strchr(a,'=')+1))
            {
               fprintf(stderr, "Missing value in -D %s\n",a);
               exit(1);
            }
            snprintf(def,ML,"%s",a);
         }
         else snprintf(def,ML,"%s=1",a);
         DefineLabel(def,&v,'D');
      }
      else if (!strncmp(argv[ic],"-l",2))
      {
         char *a = argv[ic]+2;

         if (!*a) // value in next argument
         {
            if (++ic == argc)
            {
               fprintf(stderr, "Missing value for -l\n");
               exit(1);
            }
            a = argv[ic];
         }
         if (!ParseByteValue(a,&Preset))
         {
            fprintf(stderr, "Illegal value '%s' for -l (byte value 0..255, decimal, 0xNN or $NN)\n",a);
            exit(1);
         }
         memset(ROM,Preset,sizeof(ROM));
      }
      else if (argsrc == NULL && argv[ic][0] != '-')
      {
         argsrc = argv[ic];
      }
      else
      {
         usage();
      }
   }
   OptIgnoreCase = IgnoreCase;
   OptCodeStyle  = CodeStyle;

   if (!argsrc)
   {
      printf("*** missing filename for assembler source file ***\n");
      usage();
   }

   // default file names if only source file specified:
   // prog.as9   prog.pp   prog.ls9   prog.opt

   l = strlen(argsrc);
   if (l > FNSIZE - 5) // room for extension and string terminator
   {
      fprintf(stderr,"\n*** filename too long ***\n");
      exit(1);
   }

   // check extension of form ".xxx"

   if (l > 4 && argsrc[l-4] == '.')
   {
      Src = (char *)StrNDup(argsrc,l);
      l -= 4; // length of basename
   }
   else
   {
      Src = (char *)MallocOrDie(l+5);
      memmove(Src,argsrc,l);
      memmove(Src+l,".as9",5); // add default extension
   }

   // set static filenames

   memmove(Pre,Src,l);
   memmove(Lst,Src,l);
   memmove(Sym,Src,l);

   // add extensions

   memmove(Pre+l,".pp" ,3);
   memmove(Lst+l,".ls9",4);
   memmove(Sym+l,".sym",4);

   if (!Quiet)
   {
      printf("\n");
      printf("*******************************************\n");
      printf("* Bit Shift Assembler 13-Dec-2026         *\n");
      printf("* Today is            %s         *\n",datebuffer);
      printf("* --------------------------------------- *\n");
      printf("* Source: %-31.31s *\n",Src);
      printf("* List  : %-31.31s *\n",Lst);
      if (Ipa[0]) printf("* Incl. : %-31.31s *\n",Ipa);
   }

   sf = fopen(Src,"r");
   if (!sf)
   {
      printf("Could not open <%s>\n",Src);
      exit(1);
   }
   IncludeStack[0].fp = sf;
   IncludeStack[0].Src = Src;
                   lf = AssertFileOp(fopen(Lst,"w"), "Open list file");
   if (Debug)      df = AssertFileOp(fopen("Debug.lst","w"), "Open Debug file");
   if (Preprocess) pf = AssertFileOp(fopen(Pre,"w"), "Open preprocessor file");
   if (Symbols)    yf = AssertFileOp(fopen(Sym,"w"), "Open symbol file");

   for (Pass = 1 ; Pass <= MaxPass ; ++Pass)
   {
      Phase1();
      if (!Quiet)
      {
         if (Pass == 1) printf("* Pass 1: %5d Unresolved branches       *\n",Unresolved);
         else           printf("* Pass%2d: %5d Labels changed            *\n",Pass,Changes);
      }
      if (Pass > 1 && Changes == 0) break;
   }
   Pass = 0;
   Phase2();
   WriteBinaries();
   ListUndefinedSymbols();
   qsort(lab,Labels,sizeof(struct LabelStruct),CmpAddress);
   if (yf) PrintSymbols();
   fprintf(lf,"\n\n%5d Symbols\n",Labels);
   fprintf(lf,"-------------\n");
   ListSymbols(lf,Labels,0,0xffff);
   qsort(lab,Labels,sizeof(struct LabelStruct),CmpRefs);
   ListSymbols(lf,Labels,0,0xff);
   ListSymbols(lf,Labels,0,0x4000);
   if (fclose(sf)) AssertFileOp(NULL, "Close source file");
   if (fclose(lf)) AssertFileOp(NULL, "Close list file");
   if (yf) if (fclose(yf)) AssertFileOp(NULL, "Close symbol file");
   if (df) if (fclose(df)) AssertFileOp(NULL, "Close debug file");

   if (!Quiet)
   {
      printf("* -d:%s  -i:%s  -n:%s  -o:%s  -x:%s  *\n",
            Stat(Debug),Stat(IgnoreCase),Stat(WithLiNo),
            Stat(!Optimize),Stat(SkipHex));
      printf("*******************************************\n");
      printf("* Source Lines: %6d                    *\n",TotalLiNo);
      printf("* Symbols     : %6d                    *\n",Labels);
      printf("* Macros      : %6d                    *\n",Macros);
      if (Preset)
      printf("* Preset      : %6d                    *\n",Preset);
      printf("*******************************************\n");
   }
   if (ErrNum)
      printf("* %3d ERROR%s occured%s                      *\n",
             ErrNum, ErrNum == 1 ? "" : "S", ErrNum == 1 ? " " : "");
   else if (!Quiet) printf("* OK, no errors                           *\n");
   if (!Quiet) printf("*******************************************\n\n");
   return ErrNum;
}
