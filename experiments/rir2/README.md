# RIR2 for the GCC C baseline

This C++17 build-time filter emits a C11 translation unit. It maps slots to
successive immutable unsigned temporaries. Swaps only change which temporary
represents each slot. Separate traversals produce forward and inverse functions.
The generated functions have the following ABI.

```c
void rir2_forward(uint64_t *r);
void rir2_inverse(uint64_t *r);
```

The caller provides exclusive access to an aligned array of the declared
arity, with each unsigned word zero-extended to 64 bits. There are no dynamic
checks of caller memory. The emitter checks program bounds before writing
source. Discard output on nonzero exit.

Run from experiments/rir2 with Python 3, GCC and G++ on Linux.

```sh
set -eu
python3 test.py
g++ -std=c++17 -O2 -Wall -Wextra -Werror emit.cpp -o emit
printf 'RIR2 64 02\na0001\nx0001\n' | ./emit > counter.c
gcc -std=c11 -O2 -Wall -Wextra -Werror -c counter.c -o counter.o
```

Use this object with the uint64_t pointer ABI driver counter-trace.c from
atto-source.rust/experiments/rir2. Name its result gcc.trace for the shared
counter comparison. This experiment covers a GCC AOT lowering path only.
It does not implement a guest parser, libgccjit integration or actor dispatch.
