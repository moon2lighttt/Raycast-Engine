[Raycast Engine](../README.md) / Assembly

# Two implementations of the same column

[`drawWallColumn`](../src/renderer.c) computes the visible height, the initial texture position, and the sampling step. It then calls [`drawColumnC`](../src/column.c) or [`drawColumnAsm`](../asm/column_x86_64.S). Both use the [`ColumnFn`](../include/column.h) signature. The caller clips the column and supplies valid texture coordinates, so the inner loop can skip bounds checks.

## Which parts of the frame use assembly?

Only the innermost wall strip loop has an assembly implementation. Both builds run [floor and ceiling casting](rendering.md#cast-the-floor-and-ceiling), DDA, texture selection and [sprite drawing](sprites.md) in C. The renderer saves `wallDepth[x]` before it selects a column function. The sprite pass therefore reads the same depth buffer in either build.

For example, the [106-pixel wall strip](rendering.md#project-the-wall) in [secret.map](../assets/maps/secret.map) uses C. A distant wall at depth 16 projects to 30 pixels and uses assembly in a supported build. A 30-pixel barrel still uses `drawBarrel` in C.

## Three decisions determine which code runs

1. **Configuration.** [CMake](../CMakeLists.txt) checks `RAYCAST_USE_ASM`, the target operating system, the target architecture, and the pointer size. An explicit `CMAKE_OSX_ARCHITECTURES` takes precedence on macOS. On a supported target, CMake adds the `.S` source and defines the preprocessor macro `RAYCAST_USE_ASM`.
2. **Preprocessing.** The compiler sees the call to `drawColumnAsm` in `renderer.c` only when that macro is defined. The header always declares the function. A C-only build has no calls to the assembly symbol, so the linker needs no definition for it.
3. **Rendering.** If assembly is available and `height <= 32`, the renderer calls `drawColumnAsm` and returns. Every other column goes through `drawColumnC`.

| Target | Default build |
|---|---|
| Linux or macOS targeting x86-64 | C and assembly, plus the `bench_column` executable |
| Native Apple Silicon or Linux ARM64 | C only |
| macOS targeting multiple architectures at once | C only. The architecture check expects one matching name. |
| [Windows, including x86-64](windows.md) | C only. The assembly would need the Windows x64 calling convention and COFF support. |

An option value of `ON` allows assembly when the target supports it. The configuration log reports `Wall columns: C` or `Wall columns: C + x86-64 ASM`. In the latter case, two `_Static_assert` checks verify that the C row sizes match the constants in the assembly.

## Calling convention

For this signature, x86-64 Linux and macOS pass the arguments in the same System V AMD64 registers. Pointers and integers use general-purpose registers. The two `double` arguments use a separate sequence of XMM registers.

| Argument | Register | Value on entry |
|---|---|---|
| `rows` | `rdi` | Start of the first visible screen row |
| `tex` | `rsi` | Texture address. Its pixel array is the first field. |
| `x` | `edx` | Screen column |
| `count` | `ecx` | Number of pixels to write |
| `texX` | `r8d` | Texture column |
| `shaded` | `r9d` | A nonzero value enables shading |
| `texPos` | `xmm0` | Initial vertical texture coordinate |
| `step` | `xmm1` | Increment per output row |

The function makes no nested calls and uses only caller-saved registers. It writes the result directly into the framebuffer.

## Inside the loop

- `test ecx, ecx` and `jle 3f` return immediately when `count <= 0`. Writing to `edx` and `r8d` clears the upper halves of the index registers. Two `lea` instructions add the horizontal offsets `4 * x` and `4 * texX` to the base addresses.
- `test r9d, r9d` selects one of two expansions of `column_loop`. Only the shaded expansion contains `shr`, `and`, and `or`. The branch runs once per column.
- `cvttsd2si` truncates `texPos` toward zero. `addsd` prepares the next position. `shl eax, 8` multiplies the texture row index by $256=64\cdot4$ bytes.
- `mov eax, DWORD PTR [rsi + rax]` loads a 32-bit color. The screen pointer has already advanced by $2560=640\cdot4$ bytes, so `[rdi - 2560]` writes to the current row.
- `dec ecx` and `jnz 1b` branch back to the preceding `1:` label while pixels remain.

The uppercase `.S` extension runs the C preprocessor before assembly. On macOS, `__APPLE__` selects the symbol `_drawColumnAsm` and skips ELF directives. Linux uses `drawColumnAsm`. The assembler itself processes `.macro` and `.if`.

## Apple Silicon

Use the native C build to run the engine. To compare the x86-64 implementations separately, use Clang with x86-64 support and Rosetta 2. Run the following commands from the repository root.

```bash
mkdir -p build
clang -arch x86_64 -O3 -std=c11 -DRAYCAST_USE_ASM -Iinclude \
  src/column.c asm/column_x86_64.S tests/bench_column.c \
  -o build/bench_column_x86_64
file build/bench_column_x86_64
arch -x86_64 ./build/bench_column_x86_64 --check
arch -x86_64 ./build/bench_column_x86_64
```

The standalone test uses synthetic wall columns and needs neither SDL2 nor the map and texture files. Building the entire engine with `-DCMAKE_OSX_ARCHITECTURES=x86_64` also requires an x86-64 build of SDL2. Rosetta translates both implementations in the test.

[Results and interpretation](benchmarks.md) · [Build the engine](../README.md#build-and-run)
