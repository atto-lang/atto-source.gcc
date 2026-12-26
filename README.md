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

**Scaffold only.** The `attoc-gcc` stub prints its version and **refuses every compilation request** with exit code 2 and an `ATTO-E-CAPABILITY-UNSUPPORTED` message on stderr, so nothing can mistake it for a working compiler. Built and smoke-tested locally on macOS on 2026-12-25 with Apple clang 21 + CMake; CI runs the same build and smoke test on Ubuntu (`.github/workflows/ci.yml`).

Capability state lives in [`atto-capabilities.json`](atto-capabilities.json): every feature is `not_executed`, certification `NOT_CERTIFIED`.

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
