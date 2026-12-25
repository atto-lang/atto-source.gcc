#!/usr/bin/env bash
# Smoke test for the fail-closed scaffold: --version succeeds, any compile request exits 2.
set -u
bin="${1:?usage: tests/smoke.sh PATH_TO_ATTOC_GCC}"
out="$("$bin" --version)" || { echo "FAIL: --version exited non-zero"; exit 1; }
case "$out" in "attoc-gcc "*) ;; *) echo "FAIL: unexpected version output: $out"; exit 1;; esac
"$bin" examples/hello.atto 2>/dev/null; code=$?
[ "$code" -eq 2 ] || { echo "FAIL: expected exit 2 for a compile request, got $code"; exit 1; }
echo "PASS: scaffold smoke ($out)"
