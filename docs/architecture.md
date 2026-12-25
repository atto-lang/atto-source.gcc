# atto-source.gcc architecture

Status: **scaffold** (2026-12-25). Nothing here is implemented beyond the fail-closed stub.

## Pipeline

```text
Atto source -> shared frontend facts / typed linked IR -> Atto MIR -> libgccjit (or C) -> GCC GIMPLE/RTL -> object / executable -> link with OresVM runtime (C ABI)
```

## What is shared, what is unique

| Layer | Source |
|---|---|
| Grammar and semantics | atto-spec (normative) |
| Portable core/alloc/std `.atto` | atto-common-source |
| Target profiles and capability limits | atto-target-profiles |
| Runtime root, scheduler, actor heaps (C ABI) | OresVM / ores-scheduler, consumed through the common native C ABI |
| Intermediate representation | A versioned Atto MIR interchange; until one is ratified, consume the typed linked IR contract (`atto-spec/language/typed-linked-ir-v1.md`) and record the exact schema version |
| **Unique to this repository** | GCC through **libgccjit** in AOT mode (`GCC_JIT_OUTPUT_KIND_EXECUTABLE`, `_OBJECT_FILE`, `_DYNAMIC_LIBRARY`): GIMPLE and RTL optimization without forking GCC. A first, simpler path lowers Atto MIR to portable C and invokes `gcc`; it doubles as a differential baseline. |

The long-term goal is that frontends and backends combine through the MIR interchange (for example an OCaml frontend with a GCC backend), so this repository should keep its frontend and backend halves separable.

## Milestones

0. M0 scaffold and fail-closed stub (this PR).
1. M1 consume a serialized Atto MIR subset (scalar int/bool functions) produced by an existing frontend; emit C; build with gcc; differential test against atto-source.llvm on byte-identical fixtures.
2. M2 the same subset through libgccjit AOT; compare with the C path.
3. M3 ownership drop points, aggregates, actor entry/exit through the C ABI; first guest receipts.
4. M4 continuations and multithreaded scheduler integration; LTO/PGO profiles.

## Risks and constraints

- libgccjit availability differs by distribution and is absent from Apple toolchains (`/usr/bin/gcc` on macOS is clang). Use a real GCC (for example Homebrew `gcc` or a Linux toolchain) and record its exact version.
- libgccjit is documented as having a JIT-oriented API; only its AOT output kinds are used. No guest JIT.

## Evidence rules

Each milestone is complete only with executed positive and negative fixtures recorded in atto-platform-conformance (exact head, toolchain, target, executed steps). Golden-file or host-only tests are useful but are not guest-execution evidence.
