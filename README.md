## C Assembler / Linker / Loader

This project implements a simple two-pass **assembler**, a **linker**, and a **loader** in C.  
The toolchain translates a custom assembly language into object files, links multiple modules into an executable image, and finally loads and relocates that image into a simulated memory.

### Project Structure

- **`assembler.c`**: Two-pass assembler
  - Pass 1: Builds the symbol table, handles forward references, produces an intermediate `.s` file and relocation/header metadata in a `.t` file.
  - Pass 2: Resolves forward references using the symbol table, writes the final object file `.o`, and finalizes relocation/header information in `.t`.
- **`linker.c`**: Links multiple object modules
  - Reads each module's `.t` file (relocation and header records).
  - Computes base addresses for each module, builds a global external symbol table, and generates a linked executable `<outbase>.exe` and its relocation info `<outbase>.t`.
- **`loader.c`**: Loads the linked executable into memory
  - Reads `<outbase>.exe` and `<outbase>.t`, asks the user for a load point, relocates addresses, and prints the final memory image.
- **`common.c`, `common.h`**: Shared types and helper functions used by all three stages.
- **`Makefile`**: Builds all three tools (`assembler`, `linker`, `loader`).

### Building

Requirements:
- A C compiler (e.g. `gcc`)
- A POSIX-like environment (Linux, macOS, etc.)

To build all binaries, run:

```bash
cd /Users/yarentekin/Desktop/c-assembler-linker-loader
make
```

This produces:
- `assembler`
- `linker`
- `loader`

To clean build artifacts:

```bash
make clean
```

### Assembler Usage

The assembler converts an assembly source file (`.asm`) into:
- an intermediate file `.s`
- an object file `.o`
- a relocation/header file `.t`

**Command:**

```bash
./assembler program.asm
```

**Output:**

- `program.s` – intermediate representation with resolved/marked symbols
- `program.o` – object code (location counter + bytes)
- `program.t` – relocation and header records (DAT, HDRM, ENTRY, EXTREF, modification records)

The expected assembly format uses directives and opcodes such as `PROG`, `START`, `END`, `ENTRY`, `EXTREF`, `BYTE`, `WORD`, and instructions like `LDA`, `ADD`, `SUB`, etc., as implemented in `assembler.c`.

### Linker Usage

The linker takes multiple modules (specified by their base names) and produces a single executable and its relocation information.

For each module name `MAIN`, `SBR1`, etc., the linker expects:
- `MAIN.o`, `MAIN.t`
- `SBR1.o`, `SBR1.t`

**Command:**

```bash
./linker outbase MAIN SBR1 DT
```

- `outbase` – base name of the final executable
- `MAIN`, `SBR1`, `DT`, ... – module base names (without extensions)

**Output:**

- `outbase.exe` – linked executable image (global location counters + bytes)
- `outbase.t` – global relocation information (`DAT` records for all modules)

Internally, the linker:
- Computes each module's length from its `.o` file.
- Assigns base addresses and builds a global external symbol table (ESTAB) from `ENTRY` definitions.
- Resolves external references and adjusts relocation points, tracking final relocation data in `outbase.t`.

### Loader Usage

The loader loads a linked executable into memory at a chosen load point and performs the final relocation step.

**Command:**

```bash
./loader outbase.exe outbase.t
```

You will be prompted:

```text
Enter load point:
```

After you enter an integer load address (e.g. `100`), the loader:
- Loads all bytes from `outbase.exe` into a memory array, shifted by the load point.
- Uses `outbase.t` to find all relocatable addresses and adjusts them by the load point.
- Prints the final memory image in address order, for example:

```text
Executable code in memory array for loadpoint=100
address  M[]
100  E1
101  00
102  10
...
```

### Example Workflow

1. **Assemble each module**

```bash
./assembler MAIN.asm
./assembler SBR1.asm
./assembler DT.asm
```

2. **Link modules into a single executable**

```bash
./linker PROG MAIN SBR1 DT
```

This creates `PROG.exe` and `PROG.t`.

3. **Load and relocate the executable**

```bash
./loader PROG.exe PROG.t
```

Enter a load point when prompted (e.g. `100`) and inspect the printed memory image.

### Notes

- All numeric values in object and relocation records are handled as decimal bytes (two-digit strings) as implemented in the helper routines.
- The code and comments in `assembler.c`, `linker.c`, and `loader.c` document the internal data structures (symbol table, forward reference table, direct address table, header/relocation records, ESTAB, memory layout) in more detail.

