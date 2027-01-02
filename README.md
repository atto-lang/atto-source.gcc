# atto-source.gcc

> **AI agent instructions (organization-wide):** Before working on code, issues, or pull requests, read and follow the [organization `AGENTS.md`](https://github.com/atto-lang/.github/blob/main/AGENTS.md) and this repository's [`AGENTS.md`](AGENTS.md).

AttoLang GCC / libgccjit native AOT compiler.

## Design role

**Independent production native compiler.** A second mature optimizing backend that shares no code with LLVM, so Atto can differentially test native lowering against two unrelated optimizers, reach GCC-only and embedded targets, and use GCC LTO/PGO.

- **Implementation language:** C++17
- **Toolkit:** GCC through **libgccjit** in AOT mode (`GCC_JIT_OUTPUT_KIND_EXECUTABLE`, `_OBJECT_FILE`, `_DYNAMIC_LIBRARY`): GIMPLE and RTL optimization without forking GCC. A first, simpler path lowers Atto MIR to portable C and invokes `gcc`; it doubles as a differential baseline.
- **Driver binary:** `attoc-gcc`

```text
Atto source -> shared frontend facts / typed linked IR -> Atto MIR -> libgccjit (or C) -> GCC GIMPLE/RTL -> object / executable -> link with OresVM runtime (C ABI)
```

This compiler is one of several independent `atto-source.*` implementations. Its value is that it is built on a **different toolkit** from the existing Java, Rust, LLVM, .NET, Cranelift, WASM and Forge compilers, so disagreements between implementations expose specification gaps and compiler bugs. See [`docs/architecture.md`](docs/architecture.md).

## Shared contracts (non-negotiable)

- **One language.** [atto-spec](https://github.com/atto-lang/atto-spec) defines observable semantics. Selecting this compiler must not change ownership, actor isolation, effects, suspension, failure or numeric behaviour. Unsupported constructs are **rejected with a diagnostic** (`ATTO-E-CAPABILITY-UNSUPPORTED` / `ATTO-E-BACKEND-*`), never emulated with weaker semantics.
- **Full AOT, zero guest GC.** The implementation language of this compiler may have its own runtime or GC; that runs only at compile time. Compiled guests link no tracing GC, interpreter or JIT in sealed AOT profiles.
- **Actors and continuations.** Actor-native execution, isolated actor heaps, stackless continuations, single-threaded and multithreaded parity, and the common native C ABI with the OresVM runtime root are required before any guest-execution claim.
- **Portable sources.** Core, alloc and std APIs come from [atto-common-source](https://github.com/atto-lang/atto-common-source); target constraints from [atto-target-profiles](https://github.com/atto-lang/atto-target-profiles). Do not fork them here.
- **Evidence.** Positive and negative guest results go to [atto-platform-conformance](https://github.com/atto-lang/atto-platform-conformance) and [atto-compilers-parity-testing](https://github.com/atto-lang/atto-compilers-parity-testing) as `passed`, `failed`, `unsupported` or `not executed`, with exact head, toolchain, target and nonzero executed steps. Host-only, parser-only and zero-step CI are NOT_EXECUTED.
- **Tooling.** Diagnostics follow [portable compiler diagnostics](https://github.com/atto-lang/atto-spec/blob/main/language/compiler-diagnostics-v1.md) and the structured `--diagnostics-v1/v2` transport. Editor support goes through the semantic provider interface proposed in [atto-spec#1062](https://github.com/atto-lang/atto-spec/pull/1062), not a second parser.
- **Naming.** Callables are `snake_case`, types `UpperCamelCase`. Source files use `.atto`.

## Current status

**Default build.** The `attoc-gcc` stub prints its version and **refuses every compilation request** with exit code 2 and an `ATTO-E-CAPABILITY-UNSUPPORTED` message on stderr, so nothing can mistake it for a working compiler. Built and smoke-tested locally on macOS on 2026-12-25 with Apple clang 21 + CMake; CI runs the same build and smoke test on Ubuntu (`.github/workflows/ci.yml`).

Capability state lives in [`atto-capabilities.json`](atto-capabilities.json): every feature is `not_executed`, certification `NOT_CERTIFIED`.

## Hosted archive session preview

An explicit Linux x86-64 build accepts only the straight-line archive-session-v1
profile. The checker from a trusted atto-source.llvm checkout validates source,
handle ownership and grant arguments at compile time. There is no general
Atto frontend here. Keep the checker, launcher and host grants out of tenant
VMs. Use a fresh build tree and absolute paths for LLVM and SOURCE.

```sh
set -e
OBJ="$PWD/session.o"
c++ -std=c++17 -DATTO_SESSION_LIBRARY -I"$LLVM/src/main/cpp" \
  -c "$LLVM/native-deps/session-check.cpp" -o "$OBJ"
cmake -S . -B host-build -DATTO_SESSION_OBJECT="$OBJ"
cmake --build host-build
ln -s host-build/attoc-gcc driver
./driver --native-session-v1 regular archive_store session_blocking "$HASH" "$SOURCE" > guest.c
gcc -std=c11 -O2 -fPIC -c guest.c -o guest.o
cc guest.o "$LLVM/native-deps/launch.c" -o guest
```

HASH is the host-approved SHA-256 of the installed archive_store image.
Use the shared atto-platform-conformance/native-session-v1 harness for the
worker setup, denial checks and actual SQLite round trips. The compiler
object is a host tool. The guest links only the C launcher.

## Build and smoke test

```sh
cmake -S . -B build && cmake --build build && ./tests/smoke.sh build/attoc-gcc
```

## Roadmap (intent, not feature support)

- M0 scaffold and fail-closed stub (this PR).
- M1 consume a serialized Atto MIR subset (scalar int/bool functions) produced by an existing frontend; emit C; build with gcc; differential test against atto-source.llvm on byte-identical fixtures.
- M2 the same subset through libgccjit AOT; compare with the C path.
- M3 ownership drop points, aggregates, actor entry/exit through the C ABI; first guest receipts.
- M4 continuations and multithreaded scheduler integration; LTO/PGO profiles.

## Locked byte-returning native imports

Use a trusted regular Linux host and the matching atto-source.llvm
checkout. LLVM, SOURCE and all runtime paths must be absolute. HASH is
the operator-approved lowercase SHA-256. The compiler checks one import
and one return of a Bytes call. Never provide this driver to a tenant VM.

```sh
set -eu
c++ -std=c++17 -fPIC -DATTO_BUFFER_LIBRARY -I"$LLVM/src/main/cpp" \
  -c "$LLVM/native-deps/buffer-check.cpp" -o buffer.o
cmake -S . -B buffer-build -DATTO_BUFFER_OBJECT="$PWD/buffer.o"
cmake --build buffer-build
buffer-build/attoc-gcc --native-dep-v1 regular reverse reverse_blocking "$HASH" "$SOURCE" 'bytes->bytes' > guest.c
gcc -std=c11 -fPIC -c guest.c -o guest.o
cc guest.o "$LLVM/native-deps/launch.c" -o guest
./guest regular reverse reverse_blocking "$HASH" "$MANAGER" "$MANIFEST" \
  "$HELPER" "$STORE" "$LOCK" "$LENGTH" < input.bin > frame.bin
```

The trusted host supplies the ABI 1.2 lock, a private working directory,
a deadline and exactly LENGTH bytes through EOF. Require exit zero, then
one little-endian unsigned 32-bit length of at most 1048576 followed by
exactly that many bytes. The shared launcher rechecks the grant and
replaces the guest process with the manager. See
atto-platform-conformance/native-buffer-v1 for both C and C++ fixtures.
