# The Borland runtime

Read from the machine code. Points marked **[live]** were seen in the running game.

About an eighth of the program (`1000:0000` to `1000:a691`) was not written for the game. It is the run-time library of Borland C++ 4.0, which the linker put in front of the game's own code. This part explains what is in it and what it says about how the game was built.

**Method.** I read the object modules in Borland's libraries (`C0L.OBJ`, `CL.LIB`, `MATHL.LIB`, `EMU.LIB`) from a Borland C++ 4.0 CD and compared them with the EXE. Bytes that the linker changes were ignored. Most modules match completely. The C++ exception modules and a few others match only in parts, see "Library version". Functions without a public name are named after their module.

## What is linked in

| Address in `1000:` | Library part | Used for |
|---|---|---|
| `0000`–`0270` | `c0` start-up code, large model | program entry and end |
| `0271`–`04db` | `fpinit` | finds the FPU, installs the emulator |
| `04dc`–`150a` | `MATHL.LIB` | sin, cos, tan, atan2, sqrt, pow, log, number to text and back |
| `150b`–`2d24` | `CL.LIB` | exit, long arithmetic, `new`, time, rand, `printf` core |
| `2d25`–`3099` | `CL.LIB`, exception frames | C++ clean-up |
| `309a`–`606f` | `CL.LIB` | CPU test, heap, files, strings, signals |
| `6070`–`9779` | `CL.LIB`, exceptions and type information | throw, catch, `dynamic_cast` |
| `977a`–`a317` | `CL.LIB`, text screen and hardware | `delay`, `getch`, `sound`, `cprintf`, argv and environment |
| `a318`–`a691` | `CL.LIB`, class `string` | error text of the `xalloc` exception |

The emulator itself is outside this segment, near `5ba0:0000` and `5bfc:0000`. The rest of the string class is at `5e73:0000`.

Not linked in: Borland's graphics library (BGI) and the overlay manager. No code from `GRAPHICS.LIB` or `OVERLAY.LIB` is in the EXE, so the game draws with its own code and always loads completely.

## Start and end

The entry code reads the DOS version and the environment, sets up the stack, clears the uninitialised data and then runs a table of start-up functions at `5f38:c9ec`. Each entry has 6 bytes: call type, priority, address. The lowest priority number runs first.

| Priority | Functions |
|---|---|
| 2 | open the standard files |
| 0x10 | FPU, CPU type, text screen, `delay` timer, argv, environ |
| 0x1e | time zone |
| 0x20 | the `xalloc` object and 10 functions of the game, for example `33a1:12de` |

Then `main` (`33a1:001d`) runs. At the end, functions given to `atexit` run first (32 at most). Then a second table at `5f38:ca5e` runs, highest priority number first: the `xalloc` object, 4 functions of the game, and last the FPU vectors.

A divide error prints `Divide error` and ends the program with code 3 (`1000:0163`).

## Memory

- The stack is 10,240 bytes (`5f38:519a`). The game's code was compiled with stack checking: 696 places in it call the overflow routine `1000:a2ce`.
- `malloc` and `new` use the far heap (`farheap`). Blocks are multiples of 16 bytes, and each block has its own segment. The heap grows upwards; DOS memory is asked for in steps of 1 KB (`1000:3528`).
- If `new` finds no memory, it calls a handler. Borland's default handler throws an `xalloc` exception. The game replaces it at once with its own (`4f15:0004`), which only calls `abort`.
- Before some large requests the game switches the handler off, tests the result itself and switches it on again. This happens in 8 functions, for example `4ed0:000d`.

## Floating point

The game contains the full emulator. Floating point instructions are stored as interrupts 34h to 3Dh.

At the start, `1000:02ed` tests for an FPU. If there is one, the interrupts lead to code that turns them into real FPU instructions. If not, they lead to the emulator. The environment variable `87` overrides the test:

| Setting | Effect |
|---|---|
| not set | test the hardware |
| `SET 87=N` (anything but Y) | always use the emulator |
| `SET 87=Y` | use the FPU without asking the BIOS first (286 or later) |

The result is in `5f38:be30`: 0 for the emulator, 1 to 3 for the kind of FPU.

## C++ exceptions and type information

The complete exception system is there: throw, catch, stack unwinding, `typeid` and `dynamic_cast`. The game's own code uses very little of it:

- 55 game functions set up an exception frame (`1000:2d25`). Many of them handle the big-number class for money (`bigint`), so the reason is probably the clean-up of local objects.
- No game function calls throw, `typeid` or `dynamic_cast`. The only callers are in the library.
- The exceptions that exist are Borland's own: `xalloc`, `xmsg`, `string::lengtherror`, `string::outofrange`.
- The class `string` is probably only there because `xalloc` stores its message in one.

The runtime keeps its state at fixed places at the bottom of the stack segment: the object counter at `SS:0010`, the frame list at `SS:0014`, a pointer to the exception data at `SS:0016`. If there is no memory for an exception, one fixed buffer of 128 bytes is used.

## Files

File access goes through the normal C functions (`fopen`, `fread`, `fgets`, `fprintf`). There are 20 stream records at `5f38:c06e`. `printf` collects output in 80-byte pieces (`1000:27c1`). It reaches the floating point part through a pointer (`1000:9d6a`), as programs without floating point do not need it.

## Library version

The start-up code and most C modules are identical to the CD. These parts are not: `open`, `fread`, `new`, `fpinit`, the start-up error message and all exception and string modules. In the exception part the EXE has the function from the CD (`1000:2d25`) and also a second, extra form of it (`1000:2d8e`). The game's code calls the first, the library itself the second.

So the game was linked with a slightly later library than the one on this CD, probably an update of Borland C++ 4.0. This is inferred; I did not have that library.

## Notes for the Ghidra project

- `1000:007a` and `1000:033a` are not real functions. The first is a jump target in the entry code. The second starts in the middle of an instruction; the real start is `1000:02ed`.
- Real functions that are missing in the project: `1000:02ed` (FPU start-up), `1000:309a` (CPU type), `1000:8373` (`_ExceptionHandler`, the handler in every exception frame), `1000:829d` (`_Local_unwind`), `1000:a0e0` (argv), `1000:a576` (copy constructor in the string module), `1000:9108`, `1000:911a`, `1000:9128` (file name, line and name of the last throw).
