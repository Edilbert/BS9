# BS9 Referenzhandbuch

*English version: [MANUAL.md](MANUAL.md)*

BS9 (Bit Shift Assembler) ist ein Cross-Assembler für die CPUs
Motorola **6809** und Hitachi **6309**. Er läuft auf jedem Rechner mit
einem Standard-C-Compiler (Linux, macOS, Windows, ...) und erzeugt
Binärdateien, Motorola-S-Records oder Sparrow-Dateien für Rechner wie die
Thomson-MO/TO-Serie, Dragon 32/64, Tandy CoCo oder Commodore SuperPET.

Dieses Handbuch beschreibt den Assembler so, wie er in `bs9.c`
implementiert ist.

---

## Inhalt

1. [Übersetzen und Installieren](#1-übersetzen-und-installieren)
2. [Aufruf](#2-aufruf)
3. [Aufbau des Quelltexts](#3-aufbau-des-quelltexts)
4. [Symbole und Labels](#4-symbole-und-labels)
5. [Konstanten und Ausdrücke](#5-konstanten-und-ausdrücke)
6. [Befehle und Adressierungsarten](#6-befehle-und-adressierungsarten)
7. [Direktiven (Pseudo-Ops)](#7-direktiven-pseudo-ops)
8. [Datendefinition](#8-datendefinition)
9. [Bedingte Assemblierung](#9-bedingte-assemblierung)
10. [Makros](#10-makros)
11. [Module und lokale Symbole](#11-module-und-lokale-symbole)
12. [Ausgabedateien](#12-ausgabedateien)
13. [Aufbau des Listings](#13-aufbau-des-listings)
14. [Optimierung und Durchläufe](#14-optimierung-und-durchläufe)
15. [Fehler](#15-fehler)
16. [Grenzwerte](#16-grenzwerte)
17. [Unterschiede zu anderen Assemblern](#17-unterschiede-zu-anderen-assemblern)

[Anhang A: Befehlssatz der 6309](#anhang-a-befehlssatz-der-6309)  
[Anhang B: Postbytes](#anhang-b-postbytes)

---

## 1. Übersetzen und Installieren

```
gcc -o bs9 bs9.c -lm
```

oder mit GNU make oder BSD make:

```
make                 # übersetzt bs9 und form9
sudo make install    # installiert Programme und Handbuchseiten
make syntax          # installiert die vim-Syntaxdatei 6809.vim
make WIN=y           # erzeugt mit MinGW ein Windows-Programm
```

Das Standardpräfix ist `/usr/local`. Die Programme liegen in `PREFIX/bin`.
Die Handbuchseiten liegen unter Linux, macOS und FreeBSD in
`PREFIX/share/man`, unter OpenBSD und NetBSD in `PREFIX/man`.
Mit `make install PREFIX=...` ändern Sie das Präfix, mit `MANDIR`
nur das Verzeichnis der Handbuchseiten. Für den Paketbau lässt sich
`DESTDIR` voranstellen.
Mit `man bs9` lesen Sie die Handbuchseite. Falls Ihr System die deutsche
Fassung nicht automatisch auswählt, verwenden Sie
`man -M /usr/local/share/man/de bs9` und passen Sie den Pfad bei Bedarf an.

---

## 2. Aufruf

```
bs9 [Optionen] <Quelltext>
```

Hat `<Quelltext>` keine Endung der Form `.xxx`, wird `.as9` angehängt:
`bs9 hello` liest `hello.as9`.

### Optionen

| Option | Bedeutung |
|--------|-----------|
| `-D name` / `-Dname` | Symbol `name` mit dem Wert 1 definieren |
| `-D name=wert` / `-Dname=wert` | Symbol `name` mit `wert` definieren (beliebiger Ausdruck) |
| `-I pfad` / `-Ipfad` | Suchpfad für `INCLUDE`-Dateien, die nicht gefunden werden (nur einer) |
| `-i` | Groß-/Kleinschreibung bei Symbolen ignorieren (wie `CASE -` am Anfang) |
| `-l wert` / `-lwert` | Gesamten Speicher mit einem Bytewert vorbelegen (`255`, `$FF` oder `0xFF`) |
| `-m` | Motorola-/Thomson-Stil: ein Leerzeichen beendet den Operanden, der Rest der Zeile ist Kommentar |
| `-n` | Zeilennummern im Listing ausgeben |
| `-o` | Sprünge und Verzweigungen nicht optimieren (siehe [Kapitel 14](#14-optimierung-und-durchläufe)) |
| `-p` | Vorverarbeiteten Quelltext (Makros expandiert, Bedingungen aufgelöst) nach `<name>.pp` schreiben |
| `-q` | Ruhig: nur Fehler ausgeben |
| `-d` | Debug-Informationen nach `Debug.lst` schreiben |
| `-x` | Eine Listing-Datei assemblieren: die Hex-Spalten vor jeder Zeile überspringen |
| `-h` | Übersicht der Optionen ausgeben |

Mit `-D` definierte Symbole können mit `IF`, `IFDEF` und `IFNDEF`
abgefragt werden. Wird dasselbe Symbol im Quelltext mit einem anderen
Wert oder als Label noch einmal definiert, ist das ein Fehler.

### Dateien

| Datei | Inhalt |
|-------|--------|
| `<name>.as9` | Quelltext |
| `<name>.ls9` | Listing mit Querverweisen (wird immer geschrieben) |
| `<name>.sym` | Symboldatei |
| `<name>.pp`  | Vorverarbeiteter Quelltext (`-p`) |
| `Debug.lst`  | Debug-Ausgabe (`-d`) |

Binärdateien werden nicht automatisch geschrieben, sondern im Quelltext
mit `STORE` angefordert (siehe [Kapitel 12](#12-ausgabedateien)).

Der Rückgabewert ist die Anzahl der Fehler (0 = Erfolg).

---

## 3. Aufbau des Quelltexts

Eine Quelltextzeile hat die Form

```
[label[:]]  [mnemonic | direktive | makroaufruf]  [operand]  [; kommentar]
```

* Bei Mnemonics, Direktiven und Registernamen spielt Groß-/Kleinschreibung
  **keine** Rolle.
* Bei Symbolen wird Groß-/Kleinschreibung unterschieden, außer mit `-i`
  oder `CASE -`.
* Ein Label darf eingerückt sein. Jedes Wort am Zeilenanfang, das kein
  Mnemonic, keine Direktive, kein Schlüsselwort und kein Makroname ist,
  wird als Label genommen. Ein falsch geschriebenes Mnemonic wird deshalb
  ohne Fehlermeldung zum Label; prüfe die Symboltabelle auf unbenutzte
  Symbole.
* Ein Doppelpunkt nach einem Label ist erlaubt und wird ignoriert.
* Eine Zeile darf höchstens 255 Zeichen lang sein.

### Kommentare

| Form | Bedeutung |
|------|-----------|
| `; text` | Kommentar bis zum Zeilenende (auch nach einem Befehl) |
| `*` am Zeilenanfang | Kommentarzeile, außer bei `* = adresse` |
| Leerzeile | wird ignoriert |
| Zeile beginnt mit `/*` oder `\*` | Kommentar; schaltet außerdem auf den Stil von `-m` um |

Ohne `-m` ist Text nach einem vollständigen Befehl ohne vorangestelltes
`;` ein Fehler (`NOP 5`, `LDA $1234 junk`). Mit `-m` ist alles nach dem
ersten Leerzeichen im Operandenfeld Kommentar.

---

## 4. Symbole und Labels

Symbolnamen beginnen mit einem Buchstaben, `_` oder `.` und dürfen
Buchstaben, Ziffern, `_`, `.` und `$` enthalten. Namen, die mit `.`
beginnen, sind lokal zum aktuellen Modul (siehe
[Kapitel 11](#11-module-und-lokale-symbole)).

Mnemonics und Direktiven können nicht als Symbole verwendet werden.

### Symbole definieren

```
LABEL     LDX  #0          ; LABEL = aktueller Programmzähler
TXTPTR    =    $21B8       ; Konstante
OLDPTR    EQU  $21BA       ; Konstante (wie =)
COUNT     SET  5           ; Variable, kann mit SET neu zugewiesen werden
RED       ENUM 1           ; Aufzählung: RED = 1
GREEN     ENUM             ; letzter ENUM-Wert + 1 = 2
BLUE      ENUM             ; 3
CURSOR    BSS  2           ; CURSOR = BSS-Zähler, BSS-Zähler += 2
```

Regeln:

* Ein Label, eine Konstante (`EQU`/`=`/`ENUM`) oder ein `BSS`-Label darf
  nur einmal definiert werden. Eine zweite Definition an anderer Stelle
  wird zusammen mit der Stelle der ersten Definition gemeldet.
* `EQU`/`=` dürfen eine Definition nur mit **demselben** Wert wiederholen.
* `SET`-Variablen dürfen jederzeit neu zugewiesen werden.
* Ein undefiniertes Symbol in einem Ausdruck wird am Ende der
  Assemblierung gemeldet; im Code ist es ein Fehler.

### Sondersymbole

| Symbol | Wert |
|--------|------|
| `*` | aktueller Programmzähler (an Operandenposition) |
| `&` | aktueller BSS-Zähler |
| `?name` | Anzahl Bytes der Datenzeile mit dem Label `name` (siehe unten) |

`?name` liefert die Länge der `BYTE`-, `FCB`-, `FCC`-, `WORD`-, `FDB`-
oder `LONG`-Zeile an der Adresse von `name`:

```
Msg     BYTE "Hello"
        LDB  #?Msg          ; LDB #5
```

---

## 5. Konstanten und Ausdrücke

Alle Werte sind vorzeichenbehaftete 32-Bit-Ganzzahlen. Der Wert
`$5A5AA5A5` ist intern als Kennung für undefinierte Werte reserviert und
kann nicht verwendet werden.

### Konstanten

| Form | Beispiel | Wert |
|------|----------|------|
| dezimal | `100` | 100 |
| hexadezimal | `$FFD2` | $FFD2 |
| hexadezimal (Suffix) | `0FFh`, `1234H` | höchstens 5 Ziffern, muss mit einer Ziffer beginnen |
| binär | `%10100101` | $A5 |
| binär mit Leerzeichen | `%1010 0101` | $A5 |
| binär mit Symbolen | `%..*.*.**` | `*` = 1, `.` = 0 |
| Zeichen | `'A'` | $41 |
| Zeichen mit Escape | `'\n'` `'\r'` `'\a'` `'\e'` `'\0'` | 10, 13, 7, 27, 0 |
| Apostroph / Backslash | `'\''` / `'\'` | $27 / $5C |
| mehrere Zeichen | `"AB"` | $4142 (1 bis 4 Zeichen, Big Endian) |

Eine Dezimalkonstante mit nachfolgendem `A`-`F` ist ein Fehler („leading
$ for hex missing“).

### Operatoren

Unäre Operatoren:

| Operator | Bedeutung |
|----------|-----------|
| `+` `-` | Vorzeichen |
| `!` | logisches NICHT (Ergebnis 0 oder 1) |
| `~` | bitweises NICHT |
| `<` | Direct- bzw. 8-Bit-Modus erzwingen (wählt **nicht** das Low-Byte aus) |
| `>` | Extended- bzw. 16-Bit-Modus erzwingen |
| `( )` `[ ]` | Klammern (beide Arten) |

Binäre Operatoren, höchste Priorität zuerst (gleiche Priorität: von
links nach rechts):

| Priorität | Operatoren | Bedeutung |
|-----------|------------|-----------|
| 11 | `*` `/` | Multiplikation, ganzzahlige Division |
| 10 | `+` `-` | Addition, Subtraktion |
| 9  | `<<` `>>` | Linksschieben, arithmetisches Rechtsschieben |
| 8  | `<` `<=` `>` `>=` | Vergleich (Ergebnis 0 oder 1) |
| 7  | `==` `!=` | gleich, ungleich |
| 6  | `&` | bitweises UND |
| 5  | `^` | bitweises XOR |
| 4  | `\|` | bitweises ODER |
| 3  | `&&` | logisches UND |
| 2  | `\|\|` | logisches ODER |

Die Prioritäten entsprechen denen von C. Überlauf des 32-Bit-Bereichs,
Division durch null und Schieben um mehr als 31 Bit sind Fehler.

```
        LDX  #Table+2*[LEN-1]
        LDA  #(MASK & $F0) >> 4
        FDB  *-Start
```

---

## 6. Befehle und Adressierungsarten

### CPU-Auswahl

```
CPU = 6309          ; vollständiger 6309-Befehlssatz (Voreinstellung)
CPU = 6809          ; nur 6809: 6309-Befehle und -Register sind Fehler
```

Die CPU wird zu Beginn jedes Durchlaufs auf 6309 zurückgesetzt.

### Adressierungsarten

| Art | Syntax | Beispiel |
|-----|--------|----------|
| Inherent | – | `NOP`, `CLRA`, `PSHSW` |
| Immediate | `#wert` | `LDA #$20`, `LDD #1000`, `LDQ #$12345678` |
| Direct | `adresse` (High-Byte = DP) | `LDA $12` |
| Extended | `adresse` | `LDA $1234` |
| Direct erzwungen | `<adresse` | `LDA <$12` |
| Extended erzwungen | `>adresse` | `LDA >$0012` |
| Extended indirekt | `[adresse]` | `JMP [$FFFE]` |
| Relativ | `label` | `BNE Loop` |
| Register | `reg,reg` | `TFR A,B` |
| Registerliste | `reg,reg,...` | `PSHS A,B,X` |
| Indiziert | siehe unten | `LDA 5,X` |

**Direct oder Extended** wird automatisch gewählt: Eine Adresse, deren
High-Byte dem mit `SETDP` gesetzten Wert entspricht (Voreinstellung 0),
wird direkt adressiert, sonst extended. Eine Vorwärtsreferenz wird
extended adressiert, bis ihr Wert bekannt ist.

**Immediate-Werte** werden geprüft: 8-Bit-Register erlauben -128..255,
16-Bit-Register -32768..65535. `LDQ #` nimmt einen 32-Bit-Wert oder eine
Gleitkommakonstante (`LDQ #1.5`, siehe `REAL`).

### Indizierte Adressierung

Indexregister: `X`, `Y`, `U`, `S`; auf der 6309 auch `W` (mit
Einschränkungen, siehe Tabelle).

| Syntax | Bedeutung |
|--------|-----------|
| `,R` | ohne Offset |
| `n,R` | konstanter Offset (5, 8 oder 16 Bit, automatisch gewählt) |
| `<n,R` | 8-Bit-Offset erzwungen (-128..127, sonst Fehler) |
| `>n,R` | 16-Bit-Offset erzwungen |
| `A,R` `B,R` `D,R` | Akkumulator als Offset |
| `E,R` `F,R` `W,R` | Akkumulator als Offset (6309) |
| `,R+` `,R++` | nachträglich um 1 / 2 erhöhen |
| `,-R` `,--R` | vorher um 1 / 2 verringern |
| `label,PCR` | relativ zum Programmzähler: Offset = label - nächster Befehl |
| `n,PC` | Programmzähler mit konstantem Offset `n` |
| `[...]` | indirekte Form aller obigen Arten außer `,R+`, `,-R` und 5-Bit-Offsets |
| `,W` `,W++` `,--W` `n,W` | W-Register (6309), auch indirekt `[,W]` usw. |

Ein Offset von 0 (`0,X`) wird als `,X` assembliert. Das W-Register hat
nur einen 16-Bit-Offset; `<n,W` ist ein Fehler.

### Register zu Register

`TFR`, `EXG` und die 6309-Befehle `ADDR`, `ADCR`, `SUBR`, `SBCR`,
`ANDR`, `ORR`, `EORR`, `CMPR` erhalten zwei Register:

```
D X Y U S PC W V A B CC DP 0 E F      (6309)
D X Y U S PC     A B CC DP            (6809)
```

Die Registergrößen werden nicht geprüft.

### Push und Pull

```
PSHS A,B,X,PC
PULU CC,DP,Y
PSHS ALL              ; alle Register ($FF)
```

`PSHS`/`PULS` können `S` nicht sichern, `PSHU`/`PULU` nicht `U`.

### 6309-Blockübertragung

```
TFM X+,Y+             ; Quelle und Ziel erhöhen
TFM X-,Y-             ; beide verringern
TFM X+,Y              ; nur Quelle erhöhen
TFM X,Y+              ; nur Ziel erhöhen
```

Register: `D`, `X`, `Y`, `U`, `S`.

### 6309 Speicher mit Immediate-Wert (AIM, OIM, EIM, TIM)

```
AIM #$FE,$40          ; direct
AIM #$FE,$1234        ; extended
AIM #$FE,5,X          ; indiziert
AIM #$FE,[,X]         ; indirekt
```

### 6309-Bitbefehle

`BAND`, `BIAND`, `BOR`, `BIOR`, `BEOR`, `BIEOR`, `LDBT`, `STBT`:

Zwei Schreibweisen sind erlaubt:

```
BAND  A.1,$40.3       ; Punkt-Form: Register A Bit 1, Speicherbit 3 an $40
LDBT  CC.0,$12.7
BAND  A,3,1,$40       ; Komma-Form: r,Quellbit,Zielbit,Adresse
LDBT  A,5,1,$40       ; Speicherbit 5 -> Bit 1 von A
STBT  A,5,1,$40       ; Bit 5 von A -> Speicherbit 1
```

Die Komma-Form `r,sBit,dBit,addr` entspricht der Schreibweise im
HD6309-Technical-Reference, bei Atkinson, in CCASM und im MAME-Disassembler.
Die beiden Bitnummern werden in der angegebenen Reihenfolge in das Postbyte
übernommen (`RR SSS DDD`). Das Quellbit ist bei `LDBT` und den logischen
Befehlen das Speicherbit, bei `STBT` das Registerbit. Bitnummern dürfen
Ausdrücke sein.

In der Punkt-Form steht immer zuerst das Register mit seinem Bit, dann die
Adresse mit dem Speicherbit; BS9 setzt die Bits je nach Befehl richtig ins
Postbyte. `STBT A.5,$40.1` und `STBT A,5,1,$40` erzeugen denselben Code.
Die Kodierung entspricht MAME und Atkinson.

Register: `CC`, `A`, `B`. Die Adresse muss im Bereich 0..255 liegen
(Offset in der Direct Page).

### Zusatzbefehle

Diese Pseudobefehle gibt es mit `CPU = 6309`:

| Befehl | erzeugter Code |
|--------|----------------|
| `CLRX` | `LDX #0` |
| `CLRY` | `SUBR Y,Y` |
| `DECX` / `INCX` | `LEAX -1,X` / `LEAX 1,X` |
| `DECY` / `INCY` | `LEAY -1,Y` / `LEAY 1,Y` |

---

## 7. Direktiven (Pseudo-Ops)

### Programmzähler und Speicheraufteilung

| Direktive | Bedeutung |
|-----------|-----------|
| `ORG adr` | Programmzähler setzen (0..$10000) |
| `* = adr` | wie `ORG` |
| `& = adr` | BSS-Zähler setzen |
| `label BSS n` | `label` = BSS-Zähler, BSS-Zähler += n (1..32767) |
| `BSS n` | BSS-Zähler += n |
| `RMB n` / `DS n` | n Bytes reservieren (Programmzähler += n, Speicher bleibt unverändert) |
| `ALIGN n` | Programmzähler auf ein Vielfaches von n ausrichten, mit `NOP` ($12) füllen |
| `ALIGN n (w)` / `ALIGN * n (w)` | ebenso, mit Byte w füllen |
| `ALIGN & n` / `ALIGN & n (w)` | BSS-Zähler ausrichten, mit dem Wert von `-l` bzw. w füllen |
| `SECT LOC=adr` | Programmzähler setzen |
| `SETDP n` | Direct-Page-Register = n annehmen (0..255 oder eine Adresse $nn00) |
| `CPU = 6809` / `CPU = 6309` | Befehlssatz wählen |

Der Programmzähler muss vor dem ersten Code- oder Datenbyte gesetzt sein.

### Dateien

| Direktive | Bedeutung |
|-----------|-----------|
| `INCLUDE "datei"` | eine weitere Quelltextdatei assemblieren (bis zu 99 Ebenen) |
| `LOAD adr,"datei"` | Binärdatei nach `adr` laden (Programmzähler bleibt) |
| `LOAD "datei"` | Binärdatei an den Programmzähler laden und ihn weiterzählen |
| `STORE start,länge,"datei"[,format[,start]]` | Binärdatei schreiben, siehe [Kapitel 12](#12-ausgabedateien) |

### Listing und Steuerung

| Direktive | Bedeutung |
|-----------|-----------|
| `LIST +` / `LIST -` | Listing ein- / ausschalten |
| `MACLIST ON` / `MACLIST OFF` | expandierte Makrozeilen im Listing zeigen / nicht zeigen (auch `1` / `0`) |
| `CASE +` / `CASE -` | Groß-/Kleinschreibung bei Symbolen unterscheiden / nicht unterscheiden |
| `SIZE` | Größe des aktuellen Moduls im Listing ausgeben |
| `END` | Assemblierung beenden (in einer Include-Datei: Ende dieser Datei) |
| `#error text` | mit Fehlermeldung abbrechen (normalerweise innerhalb von `IF`) |
| `TTL`, `EXTERN`, `INTERN` | werden ignoriert |
| `FORMLN n` | Zeilen pro Seite (ohne Funktion) |

---

## 8. Datendefinition

| Direktive | Bedeutung |
|-----------|-----------|
| `BYTE`  | Bytes, Strings; Werte außerhalb -128..255 werden als 16-Bit-Wort gespeichert |
| `FCB` / `DB` | Bytes und Strings; jeder Wert ist ein Byte (-128..255) |
| `FCC` | Strings (gleiche Regeln wie `BYTE`) |
| `BHEX` | wie `BYTE`, aber Zahlen sind hexadezimal ohne `$` |
| `WORD` / `FDB` / `DW` | 16-Bit-Worte, Big Endian (-32768..65535) |
| `LONG` | 32-Bit-Werte, Big Endian |
| `REAL` | 32-Bit-Gleitkommawerte |
| `FILL n (w)` | n Bytes mit dem Wert w |
| `BITS` | ein Byte aus 8 Bitsymbolen |
| `C5TO3` | gepackte 5-Bit-Zeichen |
| `CMAP` | ein Byte aus 8 Bitsymbolen (Zeichensätze) |

```
Text    BYTE  "Hello",13,0           ; 48 65 6C 6C 6F 0D 00
        BYTE  1,$1234                ; 01 12 34
        FCB   $20,"Example",0        ; 20 45 78 61 6D 70 6C 65 00
        FCB   300                    ; Fehler: außerhalb des Bereichs
Table   WORD  Start,Stop,$0200       ; 16-Bit-Adressen
        LONG  1000000                ; 00 0F 42 40
        FILL  16 ($FF)               ; 16 x $FF
        FILL  $A000-* (0)            ; auffüllen bis $9FFF
        BHEX  20,FF,0D               ; 20 FF 0D
```

### Strings

Strings stehen in `"`. Escape-Sequenzen:

| Escape | Wert | Escape | Wert |
|--------|------|--------|------|
| `\r` | 13 (CR) | `\e` | 27 (ESC) |
| `\n` | 10 (LF) | `\0` | 0 |
| `\t` | 9 (TAB) | `\b` | 29 (Fettschrift) |
| `\f` | 12 (FF) | `\s` | 28 (Standardfarbe) |
| `\a` | 7 (BEL) | `\x` | x für jedes andere Zeichen |

Ein `^` nach dem schließenden Anführungszeichen setzt Bit 7 des letzten
Zeichens: `FCC "AB"^` ergibt `41 C2`.

Besondere Einträge in `BYTE`, `FCB` und `FCC`:

| Eintrag | Bedeutung |
|---------|-----------|
| `$DATE` | Datum der Assemblierung als Text, z. B. `17-Nov-2026` |
| `#"ABC"` | Hashed ASCII: 3 Zeichen `@`..`Z` gepackt in ein 16-Bit-Wort (Basis 27) |

### REAL

`REAL` speichert einen 4 Byte langen Gleitkommawert: ein Exponentbyte
(Exzess $80) und eine 24-Bit-Mantisse mit dem Vorzeichen in Bit 7 des
ersten Mantissenbytes (Microsoft-BASIC-Format).

```
        REAL  1.0                    ; 81 00 00 00
        REAL  -0.5                   ; 80 80 00 00
        REAL  cosd(60)               ; Kosinus von 60 Grad
        REAL  $81490FDB              ; Hex-Bytes
```

### BITS, CMAP

Acht Symbole, `*` für 1 und `.` für 0, durch Leerzeichen getrennt:

```
        BITS  * . * . * . * .        ; $AA
```

### C5TO3

Packt 4 Zeichen in 20 Bit und einen Typbuchstaben in die Bits 20..22,
zusammen 3 Bytes. Erlaubte Zeichen: `?`, Leerzeichen, `A`..`Z`, `2`, `3`.
Typbuchstaben: `C`=1, `D`=2, `R`=3, `W`=4, andere 0.

```
        C5TO3 "ABCDC"                ; 12 90 62
```

---

## 9. Bedingte Assemblierung

```
IF ausdruck          ; wahr, wenn der Ausdruck definiert und nicht 0 ist
IFDEF symbol         ; wahr, wenn das Symbol definiert ist
IFNDEF symbol        ; wahr, wenn das Symbol nicht definiert ist
ELSE
ENDIF
```

* Bedingungen können bis zu 9 Ebenen tief verschachtelt werden.
* Ein undefiniertes Symbol in `IF` gilt als falsch.
* Die alte Schreibweise `#if`, `#ifdef`, `#else`, `#endif` ist erlaubt.
* `ELSE` ohne `IF` und ein fehlendes `ENDIF` sind Fehler.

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

Symbole für die bedingte Assemblierung lassen sich auf der Kommandozeile
definieren: `bs9 -DMO5 os` oder `bs9 -DVERSION=3 os`.

---

## 10. Makros

### Definition

```
MACRO Name(Arg1, Arg2, ...)
        ...
ENDM

MACRO Name                     ; Makro ohne Argumente
        ...
ENDM
```

### Aufruf

```
        Name(wert1, wert2)
Label   Name(wert1, wert2)     ; Label vor einem Makroaufruf
```

Beispiel:

```
MACRO PrintString(Message)
        LDX   #Message
        LDB   #?Message
        JSR   PrintN
ENDM

OK      BYTE "\nOK\n"
        PrintString(OK)
```

wird expandiert zu

```
        LDX   #OK
        LDB   #4
        JSR   PrintN
```

Regeln:

* Bis zu 10 Argumente. Die Anzahl der Argumente beim Aufruf muss der
  Definition entsprechen.
* Argumente dürfen ausgeglichene Klammern, Strings und Zeichen in
  Anführungszeichen sowie darin enthaltene Kommas enthalten.
* Ein Argumentname wird ersetzt, wo er als ganzes Wort steht (nicht als
  Teil eines längeren Namens aus Buchstaben, Ziffern, `_`, `.`, `$`).
  Ersetzt wird auch in Strings und Kommentaren.
* Makros dürfen andere Makros aufrufen (bis zu 9 Ebenen), aber nicht sich
  selbst. Eine Makrodefinition darf keine weitere Definition enthalten.
* Makronamen dürfen keine Mnemonics, Direktiven oder Schlüsselwörter sein.
* Das Zeichen `` ` `` darf in einer Makrodefinition nicht vorkommen.
* Eine expandierte Zeile darf höchstens 255 Zeichen lang sein.
* Ein Label im Makrorumpf wird bei jedem Aufruf definiert: Ein Makro mit
  Label kann nur einmal aufgerufen werden. Für Makros, die mehrfach
  aufgerufen werden, lokale Labels in verschiedenen Modulen verwenden.

`MACLIST OFF` unterdrückt die expandierten Zeilen im Listing.

---

## 11. Module und lokale Symbole

```
MODULE Delay              ; oder SUBROUTINE Delay
.loop   LEAX -1,X
        BNE  .loop
        RTS
ENDMOD                    ; oder ENDSUB
```

`MODULE name` definiert das Label `name` an der aktuellen Adresse und
öffnet einen Gültigkeitsbereich. Symbole, die mit `.` beginnen, erhalten
darin den Modulnamen als Präfix: `.loop` wird zu `Delay.loop`. Derselbe
lokale Name kann in anderen Modulen wieder verwendet werden. Von außen
wird ein lokales Symbol mit seinem vollen Namen angesprochen
(`Delay.loop`).

Lokale Symbole können nur innerhalb eines Moduls verwendet werden.

`ENDMOD` gibt die Größe des Moduls im Listing aus.

---

## 12. Ausgabedateien

```
STORE start,länge,"datei"[,format[,start]]
```

| Format | Ausgabe |
|--------|---------|
| `BIN` (Voreinstellung) | Reine Binärdatei. Ist der letzte Parameter angegeben, steht vor den Daten die Ladeadresse (`start`) als 2 Byte Big Endian |
| `S19` / `SREC` | Motorola-S-Records: S0-Kopf, S1-Datensätze (32 Bytes), S5-Satzanzahl, S9-Startadresse, falls angegeben. Zeilenende CR LF. Hat der Dateiname keine Endung, wird `.S19` angehängt |
| `SPARROW` | 8 Byte Kopf (`S`, 3 Byte Startadresse, 2 Byte Länge, 2 Byte Prüfsumme), danach die Daten |

```
STORE $E000,$2000,"basic.rom"            ; 8-KB-Binärdatei
STORE Start,End-Start,"prog.bin",bin,1   ; Binärdatei mit Ladeadresse
STORE Start,End-Start,"prog.s19",s19,Main ; S-Records, Startadresse Main
```

Bis zu 20 `STORE`-Befehle sind möglich. Die Dateien werden nach
erfolgreicher Assemblierung geschrieben; der Bereich muss innerhalb von
64 KB liegen.

### Symboldatei

`<name>.sym` enthält die Anzahl der Symbole, eine Prüfsummenzeile
(16-Bit-Summe der Bytes $8000..$FFFF) und eine Zeile pro Symbol:

```
    9
C 0000 Checksum
  0001 FOO
B 0300 X
M 2002 Mod
  2007 Later
```

Die erste Spalte ist der Typ: `B` = BSS-Label, `M` = Modul,
`D` = mit `-D` definiert, Leerzeichen = sonstige.

---

## 13. Aufbau des Listings

```
  27 9ff6   b6    fe30         LDA     IO_SDCARD
  28 9ff9 1034 8e              ANDR    A,E       ; test IO_INCD#
  29 9ffc   27      06         BEQ     +
  ^  ^    ^    ^  ^            ^       ^         ^
  |  |    |    |  |            |       |         \- Kommentar
  |  |    |    |  |            |       \----------- Operand
  |  |    |    |  |            \------------------- Mnemonic
  |  |    |    |  \----- Adresse/Wert des Operanden (Wort oder Byte)
  |  |    |    \-------- Postbyte
  |  |    \------------- Opcode (Byte oder Wort)
  |  \------------------ Programmadresse
  \--------------------- Zeilennummer (Option -n)
```

Andere Zeilen zeigen den Wert der Definition (Konstanten, `BSS`,
`SETDP`, `CPU`), `TRUE`/`FALSE` bei Bedingungen und `SKIP` bei Zeilen in
falschen Bedingungsblöcken.

Am Ende enthält das Listing die Symboltabelle dreimal:

1. alle Symbole nach Wert sortiert,
2. Symbole mit Werten $0000..$00FF nach Anzahl der Verweise sortiert,
3. Symbole mit Werten $0000..$4000 nach Anzahl der Verweise sortiert.

Jeder Eintrag zeigt Name, Wert, `L` bei Konstanten (EQU, SET, ENUM) und
die Zeilennummern der Definition (mit `D` markiert) und aller Verweise.

Mit `-x` kann eine Listing-Datei erneut assembliert werden: Die
Hex-Spalten vor dem Quelltext werden übersprungen.

---

## 14. Optimierung und Durchläufe

BS9 assembliert in bis zu 10 Durchläufen, bis kein Label mehr seinen
Wert ändert, und erzeugt dann in einem letzten Durchlauf den Code.

In der Voreinstellung werden Verzweigungen und Sprünge optimiert:

* Lange Verzweigungen (`LBRA`, `LBEQ`, ...) werden kurz, wenn das Ziel
  in Reichweite liegt.
* Kurze Verzweigungen außerhalb der Reichweite werden lang
  (`BRA` → `LBRA`, `BEQ` → `LBEQ`, ...).
* `JMP` und `JSR` mit einem Ziel in Reichweite einer kurzen Verzweigung
  werden zu `BRA` und `BSR`. `JMP >label` und `JSR >label` werden nie
  geändert.

Mit `-o` bleiben lange Verzweigungen lang und `JMP`/`JSR` unverändert.
Kurze Verzweigungen außerhalb der Reichweite werden trotzdem lang.

---

## 15. Fehler

Die meisten Fehler beenden die Assemblierung sofort. Die Meldung zeigt
Datei, Zeilennummer, Quelltextzeile und eine Markierung an der
Fehlerstelle:

```
*** Error in file test.as9 line 12:
Junk after operand
 lda $1234 junk
```

Undefinierte Symbole werden am Ende aufgelistet und als Fehler gezählt.
Der Rückgabewert von `bs9` ist die Anzahl der Fehler.

Typische Fehler:

| Meldung | Ursache |
|---------|---------|
| `Label [X] already defined in file F line N` | zweite Definition eines Labels oder einer Konstante |
| `Multiple assignments for label [X]` | `EQU` mit anderem Wert |
| `Phase error label [X]` | Wert eines Labels weicht im letzten Durchlauf ab |
| `Use of an undefined label` | undefiniertes Symbol im Code |
| `Immediate value out of range` | Wert passt nicht ins Register |
| `8 bit offset out of range` | `<n,R` mit n außerhalb -128..127 |
| `FCB value ... out of range` | `FCB`-Wert außerhalb -128..255 (stattdessen `BYTE` verwenden) |
| `Junk after operand` | Text nach einem vollständigen Operanden ohne `;` |
| `6309 instruction not allowed with CPU = 6809` | 6309-Code im 6809-Modus |
| `Undefined program counter (missing ORG)` | Code vor dem ersten `ORG` |

---

## 16. Grenzwerte

| Element | Grenze |
|---------|--------|
| Zeilenlänge | 255 Zeichen (auch für expandierte Makrozeilen) |
| Symbole | 8000 |
| Makros | 200 |
| Makroargumente | 10 |
| Makroverschachtelung | 9 Ebenen |
| Verschachtelung von Bedingungen | 9 Ebenen |
| Verschachtelung von Include-Dateien | 99 Ebenen |
| `STORE`-Befehle | 20 |
| Durchläufe | 10 |
| Adressraum | 64 KB |

---

## 17. Unterschiede zu anderen Assemblern

Im Vergleich mit lwasm und dem Motorola-Assembler:

* `BYTE` speichert Werte außerhalb des Bytebereichs als 16-Bit-Worte.
  `FCB` speichert einzelne Bytes, meldet aber Werte außerhalb -128..255
  als Fehler (lwasm schneidet sie ohne Meldung ab).
* Strings sind in `FCB` erlaubt; `FCB "AB"` speichert zwei Bytes.
* `FCC` unterstützt Escape-Sequenzen und zusätzliche Werte, aber keine
  beliebigen Begrenzer (`FCC /text/` wird nicht unterstützt).
* Kurze Verzweigungen außerhalb der Reichweite werden automatisch
  verlängert.
* Bitbefehle können in der Punkt-Form `BAND A.1,$40.3` oder in der
  Komma-Form `BAND A,3,1,$40` (lwasm, Atkinson, CCASM) geschrieben werden
  und erwarten eine Adresse 0..255.
* Zusätzliche Operatoren `<<`, `>>`, `!`, `==`, `!=`, `<`, `<=`, `>`,
  `>=`, `&&`, `||`.
* Zusätzliche Funktionen: Makros mit Argumenten, `MODULE`-Bereiche,
  `ENUM`, `BSS`, `?name`, `PSHS ALL`, `BHEX`, `C5TO3`, `REAL`, `$DATE`,
  Hashed ASCII.

---

## Anhang A: Befehlssatz der 6309

Alle Befehle der 6309 in alphabetischer Reihenfolge. Die Liste umfasst die
6809-Befehle; die nur auf der 6309 vorhandenen sind mit † markiert
(mit `CPU = 6809` meldet BS9 sie als Fehler). Die Opcodes stammen aus der
Befehlstabelle von BS9.

**Spalten.** *Imm*, *Dir*, *Idx*, *Ext*: Opcode für unmittelbare, direkte,
indizierte und erweiterte Adressierung. Bei indizierter Adressierung folgt
das Postbyte (siehe [Anhang B](#anhang-b-postbytes)).
*Sonst*: inhärent, `r` = Registerpostbyte (Anhang B), `rel` = relative Adresse.
Vierstellige Opcodes beginnen mit dem Präfix `$10` oder `$11`.

**Flags** `HNZVC`: `↕` nach dem Ergebnis gesetzt, `0`/`1` gelöscht/gesetzt,
`-` unverändert, `?` undefiniert, `CC` = CC wird direkt geschrieben. Die
Flags E, F und I ändern nur Interrupts, `SWI`, `CWAI`, `RTI` und Befehle
mit CC als Ziel.

**Operanden.** `M` = Byte im Speicher (bzw. unmittelbarer Wert), `M:M+1` =
16-Bit-Wort, `M:M+3` = 32-Bit-Wert, `#` = unmittelbarer Wert, `r0,r1` =
Register im Postbyte (`ADDR r0,r1`), `r.d`, `M.s` usw. = Bit des Registers
(CC, A, B) bzw. der Direct-Page-Adresse, `s` = Quellbit, `d` = Zielbit;
in der Komma-Form `r,s,d,adr` (siehe [6309-Bitbefehle](#6309-bitbefehle)), Q = D:W (D höherwertig).

Taktzyklen sind nicht angegeben (siehe Atkinson, *Motorola 6809 and
Hitachi 6309 Programmer's Reference*). Die BS9-Zusatzbefehle `CLRX`,
`CLRY`, `DECX`, `DECY`, `INCX`, `INCY` stehen im Abschnitt [Zusatzbefehle](#zusatzbefehle).

| Befehl | Imm | Dir | Idx | Ext | Sonst | HNZVC | Funktion |
|--------|-----|-----|-----|-----|-------|-------|----------|
| `ABX` |  |  |  |  | 3A | `-----` | X ← X + B (vorzeichenlos) |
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
| `AIM`† |  | 02 | 62 | 72 |  | `-↕↕0-` | M ← M ∧ # |
| `ANDA` | 84 | 94 | A4 | B4 |  | `-↕↕0-` | A ← A ∧ M |
| `ANDB` | C4 | D4 | E4 | F4 |  | `-↕↕0-` | B ← B ∧ M |
| `ANDCC` | 1C |  |  |  |  | `CC` | CC ← CC ∧ # |
| `ANDD`† | 1084 | 1094 | 10A4 | 10B4 |  | `-↕↕0-` | D ← D ∧ M:M+1 |
| `ANDR`† |  |  |  |  | 1034 r | `-↕↕0-` | r1 ← r1 ∧ r0 |
| `ASL` |  | 08 | 68 | 78 |  | `?↕↕↕↕` | M: links schieben, b7 → C |
| `ASLA` |  |  |  |  | 48 | `?↕↕↕↕` | A: links schieben, b7 → C |
| `ASLB` |  |  |  |  | 58 | `?↕↕↕↕` | B: links schieben, b7 → C |
| `ASLD`† |  |  |  |  | 1048 | `-↕↕↕↕` | D: links schieben, b15 → C |
| `ASR` |  | 07 | 67 | 77 |  | `?↕↕-↕` | M: arithmetisch rechts schieben, b0 → C |
| `ASRA` |  |  |  |  | 47 | `?↕↕-↕` | A: arithmetisch rechts schieben, b0 → C |
| `ASRB` |  |  |  |  | 57 | `?↕↕-↕` | B: arithmetisch rechts schieben, b0 → C |
| `ASRD`† |  |  |  |  | 1047 | `-↕↕-↕` | D: arithmetisch rechts schieben, b0 → C |
| `BAND`† |  | 1130 |  |  |  | `-----` | r.d ← r.d ∧ M.s |
| `BCC` |  |  |  |  | 24 rel | `-----` | Sprung (8 Bit) wenn C = 0 |
| `BCS` |  |  |  |  | 25 rel | `-----` | Sprung (8 Bit) wenn C = 1 |
| `BEOR`† |  | 1134 |  |  |  | `-----` | r.d ← r.d ⊕ M.s |
| `BEQ` |  |  |  |  | 27 rel | `-----` | Sprung (8 Bit) wenn Z = 1 |
| `BGE` |  |  |  |  | 2C rel | `-----` | Sprung (8 Bit) wenn N ⊕ V = 0 (≥) |
| `BGT` |  |  |  |  | 2E rel | `-----` | Sprung (8 Bit) wenn Z ∨ (N ⊕ V) = 0 (>) |
| `BHI` |  |  |  |  | 22 rel | `-----` | Sprung (8 Bit) wenn C ∨ Z = 0 (>, vorzeichenlos) |
| `BHS` |  |  |  |  | 24 rel | `-----` | Sprung (8 Bit) wenn C = 0 (≥, vorzeichenlos), = BCC |
| `BIAND`† |  | 1131 |  |  |  | `-----` | r.d ← r.d ∧ ¬M.s |
| `BIEOR`† |  | 1135 |  |  |  | `-----` | r.d ← r.d ⊕ ¬M.s |
| `BIOR`† |  | 1133 |  |  |  | `-----` | r.d ← r.d ∨ ¬M.s |
| `BITA` | 85 | 95 | A5 | B5 |  | `-↕↕0-` | A ∧ M (nur Flags) |
| `BITB` | C5 | D5 | E5 | F5 |  | `-↕↕0-` | B ∧ M (nur Flags) |
| `BITD`† | 1085 | 1095 | 10A5 | 10B5 |  | `-↕↕0-` | D ∧ M:M+1 (nur Flags) |
| `BITMD`† | 113C |  |  |  |  | `--↕--` | MD ∧ # testen (Bit 6, 7), getestete Bits werden gelöscht |
| `BLE` |  |  |  |  | 2F rel | `-----` | Sprung (8 Bit) wenn Z ∨ (N ⊕ V) = 1 (≤) |
| `BLO` |  |  |  |  | 25 rel | `-----` | Sprung (8 Bit) wenn C = 1 (<, vorzeichenlos), = BCS |
| `BLS` |  |  |  |  | 23 rel | `-----` | Sprung (8 Bit) wenn C ∨ Z = 1 (≤, vorzeichenlos) |
| `BLT` |  |  |  |  | 2D rel | `-----` | Sprung (8 Bit) wenn N ⊕ V = 1 (<) |
| `BMI` |  |  |  |  | 2B rel | `-----` | Sprung (8 Bit) wenn N = 1 |
| `BNE` |  |  |  |  | 26 rel | `-----` | Sprung (8 Bit) wenn Z = 0 |
| `BOR`† |  | 1132 |  |  |  | `-----` | r.d ← r.d ∨ M.s |
| `BPL` |  |  |  |  | 2A rel | `-----` | Sprung (8 Bit) wenn N = 0 |
| `BRA` |  |  |  |  | 20 rel | `-----` | Sprung (8 Bit), immer |
| `BRN` |  |  |  |  | 21 rel | `-----` | Sprung (8 Bit), nie (NOP) |
| `BSR` |  |  |  |  | 8D rel | `-----` | PC auf S retten, PC ← PC + rel8 |
| `BVC` |  |  |  |  | 28 rel | `-----` | Sprung (8 Bit) wenn V = 0 |
| `BVS` |  |  |  |  | 29 rel | `-----` | Sprung (8 Bit) wenn V = 1 |
| `CLR` |  | 0F | 6F | 7F |  | `-0100` | M ← 0 |
| `CLRA` |  |  |  |  | 4F | `-0100` | A ← 0 |
| `CLRB` |  |  |  |  | 5F | `-0100` | B ← 0 |
| `CLRD`† |  |  |  |  | 104F | `-0100` | D ← 0 |
| `CLRE`† |  |  |  |  | 114F | `-0100` | E ← 0 |
| `CLRF`† |  |  |  |  | 115F | `-0100` | F ← 0 |
| `CLRW`† |  |  |  |  | 105F | `-0100` | W ← 0 |
| `CMPA` | 81 | 91 | A1 | B1 |  | `?↕↕↕↕` | A − M (nur Flags) |
| `CMPB` | C1 | D1 | E1 | F1 |  | `?↕↕↕↕` | B − M (nur Flags) |
| `CMPD` | 1083 | 1093 | 10A3 | 10B3 |  | `-↕↕↕↕` | D − M:M+1 (nur Flags) |
| `CMPE`† | 1181 | 1191 | 11A1 | 11B1 |  | `?↕↕↕↕` | E − M (nur Flags) |
| `CMPF`† | 11C1 | 11D1 | 11E1 | 11F1 |  | `?↕↕↕↕` | F − M (nur Flags) |
| `CMPR`† |  |  |  |  | 1037 r | `-↕↕↕↕` | r1 − r0 (nur Flags) |
| `CMPS` | 118C | 119C | 11AC | 11BC |  | `-↕↕↕↕` | S − M:M+1 (nur Flags) |
| `CMPU` | 1183 | 1193 | 11A3 | 11B3 |  | `-↕↕↕↕` | U − M:M+1 (nur Flags) |
| `CMPW`† | 1081 | 1091 | 10A1 | 10B1 |  | `-↕↕↕↕` | W − M:M+1 (nur Flags) |
| `CMPX` | 8C | 9C | AC | BC |  | `-↕↕↕↕` | X − M:M+1 (nur Flags) |
| `CMPY` | 108C | 109C | 10AC | 10BC |  | `-↕↕↕↕` | Y − M:M+1 (nur Flags) |
| `COM` |  | 03 | 63 | 73 |  | `-↕↕01` | M ← ¬M |
| `COMA` |  |  |  |  | 43 | `-↕↕01` | A ← ¬A |
| `COMB` |  |  |  |  | 53 | `-↕↕01` | B ← ¬B |
| `COMD`† |  |  |  |  | 1043 | `-↕↕01` | D ← ¬D |
| `COME`† |  |  |  |  | 1143 | `-↕↕01` | E ← ¬E |
| `COMF`† |  |  |  |  | 1153 | `-↕↕01` | F ← ¬F |
| `COMW`† |  |  |  |  | 1053 | `-↕↕01` | W ← ¬W |
| `CWAI` | 3C |  |  |  |  | `CC` | CC ← CC ∧ #, alle Register retten, auf Interrupt warten |
| `DAA` |  |  |  |  | 19 | `-↕↕?↕` | Dezimalkorrektur von A |
| `DEC` |  | 0A | 6A | 7A |  | `-↕↕↕-` | M ← M − 1 |
| `DECA` |  |  |  |  | 4A | `-↕↕↕-` | A ← A − 1 |
| `DECB` |  |  |  |  | 5A | `-↕↕↕-` | B ← B − 1 |
| `DECD`† |  |  |  |  | 104A | `-↕↕↕-` | D ← D − 1 |
| `DECE`† |  |  |  |  | 114A | `-↕↕↕-` | E ← E − 1 |
| `DECF`† |  |  |  |  | 115A | `-↕↕↕-` | F ← F − 1 |
| `DECW`† |  |  |  |  | 105A | `-↕↕↕-` | W ← W − 1 |
| `DIVD`† | 118D | 119D | 11AD | 11BD |  | `-↕↕↕↕` | B ← D ÷ M, A ← Rest (mit Vorzeichen) ² |
| `DIVQ`† | 118E | 119E | 11AE | 11BE |  | `-↕↕↕↕` | W ← Q ÷ M:M+1, D ← Rest (mit Vorzeichen) ² |
| `EIM`† |  | 05 | 65 | 75 |  | `-↕↕0-` | M ← M ⊕ # |
| `EORA` | 88 | 98 | A8 | B8 |  | `-↕↕0-` | A ← A ⊕ M |
| `EORB` | C8 | D8 | E8 | F8 |  | `-↕↕0-` | B ← B ⊕ M |
| `EORD`† | 1088 | 1098 | 10A8 | 10B8 |  | `-↕↕0-` | D ← D ⊕ M:M+1 |
| `EORR`† |  |  |  |  | 1036 r | `-↕↕0-` | r1 ← r1 ⊕ r0 |
| `EXG` |  |  |  |  | 1E r | `-----` | Register tauschen (CC als Ziel ändert Flags) |
| `INC` |  | 0C | 6C | 7C |  | `-↕↕↕-` | M ← M + 1 |
| `INCA` |  |  |  |  | 4C | `-↕↕↕-` | A ← A + 1 |
| `INCB` |  |  |  |  | 5C | `-↕↕↕-` | B ← B + 1 |
| `INCD`† |  |  |  |  | 104C | `-↕↕↕-` | D ← D + 1 |
| `INCE`† |  |  |  |  | 114C | `-↕↕↕-` | E ← E + 1 |
| `INCF`† |  |  |  |  | 115C | `-↕↕↕-` | F ← F + 1 |
| `INCW`† |  |  |  |  | 105C | `-↕↕↕-` | W ← W + 1 |
| `JMP` |  | 0E | 6E | 7E |  | `-----` | PC ← Adresse |
| `JSR` |  | 9D | AD | BD |  | `-----` | PC auf S retten, PC ← Adresse |
| `LBCC` |  |  |  |  | 1024 rel | `-----` | Sprung (16 Bit) wenn C = 0 |
| `LBCS` |  |  |  |  | 1025 rel | `-----` | Sprung (16 Bit) wenn C = 1 |
| `LBEQ` |  |  |  |  | 1027 rel | `-----` | Sprung (16 Bit) wenn Z = 1 |
| `LBGE` |  |  |  |  | 102C rel | `-----` | Sprung (16 Bit) wenn N ⊕ V = 0 (≥) |
| `LBGT` |  |  |  |  | 102E rel | `-----` | Sprung (16 Bit) wenn Z ∨ (N ⊕ V) = 0 (>) |
| `LBHI` |  |  |  |  | 1022 rel | `-----` | Sprung (16 Bit) wenn C ∨ Z = 0 (>, vorzeichenlos) |
| `LBHS` |  |  |  |  | 1024 rel | `-----` | Sprung (16 Bit) wenn C = 0 (≥, vorzeichenlos), = LBCC |
| `LBLE` |  |  |  |  | 102F rel | `-----` | Sprung (16 Bit) wenn Z ∨ (N ⊕ V) = 1 (≤) |
| `LBLO` |  |  |  |  | 1025 rel | `-----` | Sprung (16 Bit) wenn C = 1 (<, vorzeichenlos), = LBCS |
| `LBLS` |  |  |  |  | 1023 rel | `-----` | Sprung (16 Bit) wenn C ∨ Z = 1 (≤, vorzeichenlos) |
| `LBLT` |  |  |  |  | 102D rel | `-----` | Sprung (16 Bit) wenn N ⊕ V = 1 (<) |
| `LBMI` |  |  |  |  | 102B rel | `-----` | Sprung (16 Bit) wenn N = 1 |
| `LBNE` |  |  |  |  | 1026 rel | `-----` | Sprung (16 Bit) wenn Z = 0 |
| `LBPL` |  |  |  |  | 102A rel | `-----` | Sprung (16 Bit) wenn N = 0 |
| `LBRA` |  |  |  |  | 16 rel | `-----` | Sprung (16 Bit), immer |
| `LBRN` |  |  |  |  | 1021 rel | `-----` | Sprung (16 Bit), nie (NOP) |
| `LBSR` |  |  |  |  | 17 rel | `-----` | PC auf S retten, PC ← PC + rel16 |
| `LBVC` |  |  |  |  | 1028 rel | `-----` | Sprung (16 Bit) wenn V = 0 |
| `LBVS` |  |  |  |  | 1029 rel | `-----` | Sprung (16 Bit) wenn V = 1 |
| `LDA` | 86 | 96 | A6 | B6 |  | `-↕↕0-` | A ← M |
| `LDB` | C6 | D6 | E6 | F6 |  | `-↕↕0-` | B ← M |
| `LDBT`† |  | 1136 |  |  |  | `-----` | r.d ← M.s |
| `LDD` | CC | DC | EC | FC |  | `-↕↕0-` | D ← M:M+1 |
| `LDE`† | 1186 | 1196 | 11A6 | 11B6 |  | `-↕↕0-` | E ← M |
| `LDF`† | 11C6 | 11D6 | 11E6 | 11F6 |  | `-↕↕0-` | F ← M |
| `LDMD`† | 113D |  |  |  |  | `-----` | MD ← # (Bit 0: Native Mode, Bit 1: FIRQ wie IRQ) |
| `LDQ`† | CD | 10DC | 10EC | 10FC |  | `-↕↕0-` | Q ← M:M+3 ¹ |
| `LDS` | 10CE | 10DE | 10EE | 10FE |  | `-↕↕0-` | S ← M:M+1 |
| `LDU` | CE | DE | EE | FE |  | `-↕↕0-` | U ← M:M+1 |
| `LDW`† | 1086 | 1096 | 10A6 | 10B6 |  | `-↕↕0-` | W ← M:M+1 |
| `LDX` | 8E | 9E | AE | BE |  | `-↕↕0-` | X ← M:M+1 |
| `LDY` | 108E | 109E | 10AE | 10BE |  | `-↕↕0-` | Y ← M:M+1 |
| `LEAS` |  |  | 32 |  |  | `-----` | S ← effektive Adresse |
| `LEAU` |  |  | 33 |  |  | `-----` | U ← effektive Adresse |
| `LEAX` |  |  | 30 |  |  | `--↕--` | X ← effektive Adresse |
| `LEAY` |  |  | 31 |  |  | `--↕--` | Y ← effektive Adresse |
| `LSL` |  | 08 | 68 | 78 |  | `?↕↕↕↕` | = ASL |
| `LSLA` |  |  |  |  | 48 | `?↕↕↕↕` | = ASLA |
| `LSLB` |  |  |  |  | 58 | `?↕↕↕↕` | = ASLB |
| `LSLD`† |  |  |  |  | 1048 | `-↕↕↕↕` | = ASLD |
| `LSR` |  | 04 | 64 | 74 |  | `-0↕-↕` | M: logisch rechts schieben, b0 → C |
| `LSRA` |  |  |  |  | 44 | `-0↕-↕` | A: logisch rechts schieben, b0 → C |
| `LSRB` |  |  |  |  | 54 | `-0↕-↕` | B: logisch rechts schieben, b0 → C |
| `LSRD`† |  |  |  |  | 1044 | `-0↕-↕` | D: logisch rechts schieben, b0 → C |
| `LSRW`† |  |  |  |  | 1054 | `-0↕-↕` | W: logisch rechts schieben, b0 → C |
| `MUL` |  |  |  |  | 3D | `--↕-↕` | D ← A × B (vorzeichenlos), C ← Bit 7 von B |
| `MULD`† | 118F | 119F | 11AF | 11BF |  | `-↕↕00` | Q ← D × M:M+1 (mit Vorzeichen) |
| `NEG` |  | 00 | 60 | 70 |  | `?↕↕↕↕` | M ← 0 − M |
| `NEGA` |  |  |  |  | 40 | `?↕↕↕↕` | A ← 0 − A |
| `NEGB` |  |  |  |  | 50 | `?↕↕↕↕` | B ← 0 − B |
| `NEGD`† |  |  |  |  | 1040 | `-↕↕↕↕` | D ← 0 − D |
| `NOP` |  |  |  |  | 12 | `-----` | keine Operation |
| `OIM`† |  | 01 | 61 | 71 |  | `-↕↕0-` | M ← M ∨ # |
| `ORA` | 8A | 9A | AA | BA |  | `-↕↕0-` | A ← A ∨ M |
| `ORB` | CA | DA | EA | FA |  | `-↕↕0-` | B ← B ∨ M |
| `ORCC` | 1A |  |  |  |  | `CC` | CC ← CC ∨ # |
| `ORD`† | 108A | 109A | 10AA | 10BA |  | `-↕↕0-` | D ← D ∨ M:M+1 |
| `ORR`† |  |  |  |  | 1035 r | `-↕↕0-` | r1 ← r1 ∨ r0 |
| `PSHS` |  |  |  |  | 34 r | `-----` | Register auf S legen |
| `PSHSW`† |  |  |  |  | 1038 | `-----` | W auf S legen |
| `PSHU` |  |  |  |  | 36 r | `-----` | Register auf U legen |
| `PSHUW`† |  |  |  |  | 103A | `-----` | W auf U legen |
| `PULS` |  |  |  |  | 35 r | `-----` | Register von S holen (CC: Flags) |
| `PULSW`† |  |  |  |  | 1039 | `-----` | W von S holen |
| `PULU` |  |  |  |  | 37 r | `-----` | Register von U holen (CC: Flags) |
| `PULUW`† |  |  |  |  | 103B | `-----` | W von U holen |
| `ROL` |  | 09 | 69 | 79 |  | `-↕↕↕↕` | M: links rotieren durch C |
| `ROLA` |  |  |  |  | 49 | `-↕↕↕↕` | A: links rotieren durch C |
| `ROLB` |  |  |  |  | 59 | `-↕↕↕↕` | B: links rotieren durch C |
| `ROLD`† |  |  |  |  | 1049 | `-↕↕↕↕` | D: links rotieren durch C |
| `ROLW`† |  |  |  |  | 1059 | `-↕↕↕↕` | W: links rotieren durch C |
| `ROR` |  | 06 | 66 | 76 |  | `-↕↕-↕` | M: rechts rotieren durch C |
| `RORA` |  |  |  |  | 46 | `-↕↕-↕` | A: rechts rotieren durch C |
| `RORB` |  |  |  |  | 56 | `-↕↕-↕` | B: rechts rotieren durch C |
| `RORD`† |  |  |  |  | 1046 | `-↕↕-↕` | D: rechts rotieren durch C |
| `RORW`† |  |  |  |  | 1056 | `-↕↕-↕` | W: rechts rotieren durch C |
| `RTI` |  |  |  |  | 3B | `CC` | Register von S holen (alle, wenn E = 1) |
| `RTS` |  |  |  |  | 39 | `-----` | PC von S holen |
| `SBCA` | 82 | 92 | A2 | B2 |  | `?↕↕↕↕` | A ← A − M − C |
| `SBCB` | C2 | D2 | E2 | F2 |  | `?↕↕↕↕` | B ← B − M − C |
| `SBCD`† | 1082 | 1092 | 10A2 | 10B2 |  | `-↕↕↕↕` | D ← D − M:M+1 − C |
| `SBCR`† |  |  |  |  | 1033 r | `-↕↕↕↕` | r1 ← r1 − r0 − C |
| `SEX` |  |  |  |  | 1D | `-↕↕--` | D ← B vorzeichenerweitert |
| `SEXW`† |  |  |  |  | 14 | `-↕↕--` | Q ← W vorzeichenerweitert (D ← $0000/$FFFF) |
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
| `SWI` |  |  |  |  | 3F | `-----` | alle Register retten, I und F setzen, PC ← [$FFFA] |
| `SWI2` |  |  |  |  | 103F | `-----` | alle Register retten, PC ← [$FFF4] |
| `SWI3` |  |  |  |  | 113F | `-----` | alle Register retten, PC ← [$FFF2] |
| `SYNC` |  |  |  |  | 13 | `-----` | auf Interrupt warten |
| `TFM`† |  |  |  |  | 1138–113B r | `-----` | Blockkopie, W Bytes: r0+,r1+ / r0−,r1− / r0+,r1 / r0,r1+ |
| `TFR` |  |  |  |  | 1F r | `-----` | Register kopieren r0 → r1 (CC als Ziel ändert Flags) |
| `TIM`† |  | 0B | 6B | 7B |  | `-↕↕0-` | M ∧ # (nur Flags) |
| `TST` |  | 0D | 6D | 7D |  | `-↕↕0-` | M testen (nur Flags) |
| `TSTA` |  |  |  |  | 4D | `-↕↕0-` | A testen (nur Flags) |
| `TSTB` |  |  |  |  | 5D | `-↕↕0-` | B testen (nur Flags) |
| `TSTD`† |  |  |  |  | 104D | `-↕↕0-` | D testen (nur Flags) |
| `TSTE`† |  |  |  |  | 114D | `-↕↕0-` | E testen (nur Flags) |
| `TSTF`† |  |  |  |  | 115D | `-↕↕0-` | F testen (nur Flags) |
| `TSTW`† |  |  |  |  | 105D | `-↕↕0-` | W testen (nur Flags) |

¹ Specht vermerkt im Quelltext einen Fehler der CPU: Bei `LDQ`/`STQ`
werden N und Z nach D statt nach dem ganzen Q gesetzt.

² Division durch 0 löst eine Ausnahme aus: MD Bit 7 wird gesetzt, Sprung
über den Vektor `$FFF0` (wie bei einem unbekannten Opcode, dann MD Bit 6).
Passt der Quotient nicht in B bzw. W, wird V gesetzt.

---

## Anhang B: Postbytes

Die Werte in diesem Anhang sind mit BS9 erzeugt und mit dem
MAME-Disassembler abgeglichen.

### B.1 Indizierte Adressierung

`RR` wählt das Indexregister: `00` = X, `01` = Y, `10` = U, `11` = S.
Bit 4 (`I`) wählt die indirekte Form `[...]`. Hinter dem Postbyte folgen
gegebenenfalls ein oder zwei Offset-Bytes.

| Postbyte | Form | indirekt | Zusatzbytes | Bemerkung |
|----------|------|----------|-------------|-----------|
| `0RRnnnnn` | `n,R` | – | 0 | 5-Bit-Offset −16..15 |
| `1RR00000` | `,R+` | – | 0 | |
| `1RRI0001` | `,R++` | `[,R++]` | 0 | |
| `1RR00010` | `,-R` | – | 0 | |
| `1RRI0011` | `,--R` | `[,--R]` | 0 | |
| `1RRI0100` | `,R` | `[,R]` | 0 | |
| `1RRI0101` | `B,R` | `[B,R]` | 0 | |
| `1RRI0110` | `A,R` | `[A,R]` | 0 | |
| `1RRI0111` | `E,R` | `[E,R]` | 0 | 6309 |
| `1RRI1000` | `n,R` | `[n,R]` | 1 | 8-Bit-Offset |
| `1RRI1001` | `n,R` | `[n,R]` | 2 | 16-Bit-Offset |
| `1RRI1010` | `F,R` | `[F,R]` | 0 | 6309 |
| `1RRI1011` | `D,R` | `[D,R]` | 0 | |
| `1xxI1100` | `n,PCR` | `[n,PCR]` | 1 | 8-Bit-Offset, RR beliebig (BS9: 00) |
| `1xxI1101` | `n,PCR` | `[n,PCR]` | 2 | 16-Bit-Offset |
| `1RRI1110` | `W,R` | `[W,R]` | 0 | 6309 |
| `10011111` | – | `[n]` | 2 | erweitert indirekt |

Formen mit dem Register W (nur 6309), auf Plätzen, die bei der 6809
ungültig sind:

| Postbyte | Form | Postbyte | indirekt | Zusatzbytes |
|----------|------|----------|----------|-------------|
| `$8F` | `,W` | `$90` | `[,W]` | 0 |
| `$AF` | `n,W` | `$B0` | `[n,W]` | 2 (immer 16 Bit) |
| `$CF` | `,W++` | `$D0` | `[,W++]` | 0 |
| `$EF` | `,--W` | `$F0` | `[,--W]` | 0 |

Beispiele: `LDA ,X+` = `A6 80`, `LDA [B,S]` = `A6 F5`, `LDA -16,X` =
`A6 10`, `LDA [$1234]` = `A6 9F 12 34`.

### B.2 Registercodes (TFR, EXG, ADDR … CMPR)

Postbyte: oberes Nibble = erstes Register (`r0`), unteres Nibble = zweites
Register (`r1`). Beispiel: `TFR D,X` = `1F 01`, `ADDR W,D` = `10 30 60`.

| Code | Register | Code | Register |
|------|----------|------|----------|
| `0` | D | `8` | A |
| `1` | X | `9` | B |
| `2` | Y | `A` | CC |
| `3` | U | `B` | DP |
| `4` | S | `C` | 0 (6309) |
| `5` | PC | `D` | 0 (6309, BS9 verwendet D) |
| `6` | W (6309) | `E` | E (6309) |
| `7` | V (6309) | `F` | F (6309) |

### B.3 PSHS, PULS, PSHU, PULU

Jedes Bit des Postbytes steht für ein Register. Gesichert wird von
Bit 7 nach Bit 0, geholt in umgekehrter Reihenfolge. CC liegt also nach
dem Sichern auf der niedrigsten Adresse.

| Bit | 7 | 6 | 5 | 4 | 3 | 2 | 1 | 0 |
|-----|---|---|---|---|---|---|---|---|
| Register | PC | U bzw. S | Y | X | DP | B | A | CC |

Bei `PSHS`/`PULS` steht Bit 6 für U, bei `PSHU`/`PULU` für S. W wird mit
den eigenen Befehlen `PSHSW`, `PULSW`, `PSHUW`, `PULUW` gesichert.
Beispiel: `PSHS PC,U,Y,X,DP,B,A,CC` = `34 FF`, `PULU S` = `37 40`.

### B.4 TFM

Postbyte: oberes Nibble = Quelle (`r0`), unteres Nibble = Ziel (`r1`), mit
den Codes 0–4 aus B.2 (D, X, Y, U, S). W enthält die Anzahl der Bytes.

| Opcode | Form | Quelle | Ziel |
|--------|------|--------|------|
| `$1138` | `TFM r0+,r1+` | erhöhen | erhöhen |
| `$1139` | `TFM r0-,r1-` | verringern | verringern |
| `$113A` | `TFM r0+,r1` | erhöhen | fest |
| `$113B` | `TFM r0,r1+` | fest | erhöhen |

Beispiel: `TFM X+,Y+` = `11 38 12`.

### B.5 Bitbefehle (BAND … STBT)

```
Bit:    7  6 | 5  4  3 | 2  1  0
         R R |  S S S  |  D D D
```

| Feld | Bedeutung |
|------|-----------|
| `RR` | Register: `00` = CC, `01` = A, `10` = B, `11` ungültig |
| `SSS` | Quellbit: Speicherbit, bei `STBT` Registerbit |
| `DDD` | Zielbit: Registerbit, bei `STBT` Speicherbit |

Nach dem Postbyte folgt das niederwertige Byte der Direct-Page-Adresse.
Beispiel: `LDBT A,5,1,$40` = `LDBT A.1,$40.5` = `11 36 69 40`.

### B.6 MD-Register (LDMD, BITMD)

| Bit | Schreiben (`LDMD`) | Lesen (`BITMD`) |
|-----|--------------------|-----------------|
| 0 | 1 = Native Mode | – |
| 1 | 1 = FIRQ sichert alle Register wie IRQ | – |
| 6 | – | 1 = unbekannter Opcode |
| 7 | – | 1 = Division durch 0 |

`BITMD` testet nur die Bits 6 und 7 und löscht die getesteten Bits.
