#!/usr/bin/env bash
# Builds libffi for wasm32-wasip1 with the WASI SDK and runs the C tests of the
# testsuite under Node, without DejaGnu: a test passes if it compiles and
# exits with 0. Tests that a dg-do or dg-skip-if directive keeps to other
# targets are skipped.

set -e
: "${WASI_SDK_PATH:?Set WASI_SDK_PATH to the directory of a WASI SDK}"
cd "$(dirname "$0")/../.."

BUILD=build_wasi
BIN=$WASI_SDK_PATH/bin
[ -f configure ] || autoreconf -fiv
mkdir -p $BUILD/tests
(cd $BUILD &&
  ../configure --host=wasm32-wasip1 CC="$BIN/clang" AR="$BIN/llvm-ar" RANLIB="$BIN/llvm-ranlib" \
    NM="$BIN/llvm-nm" --disable-shared --disable-docs --disable-dependency-tracking &&
  make) > $BUILD/build.log 2>&1 || { cat $BUILD/build.log; exit 1; }

# The embedder (ffi-host.mjs) needs the function table and the stack pointer.
LDFLAGS="-Wl,--export-table,--growable-table,--export=__stack_pointer"
# What the tests need: a larger stack, printf of long double, and setjmp.
CFLAGS="-O2 -w -mllvm -wasm-enable-sjlj"
LDFLAGS="$LDFLAGS -Wl,-z,stack-size=1048576 -lc-printscan-long-double -lsetjmp"
failed=0
for test in testsuite/libffi.{call,closures,complex}/*.c; do
  out=$BUILD/tests/$(basename "$test" .c)
  if grep -Eq 'dg-do run \{ target [^{]|dg-skip-if .* wasm' "$test"; then
    echo "UNSUPPORTED: $test"
  elif "$BIN/clang" $CFLAGS -I$BUILD -I$BUILD/include -Iinclude "$test" $BUILD/.libs/libffi.a $LDFLAGS \
         -o "$out.wasm" > "$out.log" 2>&1 &&
       node testsuite/wasi/run.mjs "$out.wasm" >> "$out.log" 2>&1; then
    echo "PASS: $test"
  else
    echo "FAIL: $test"
    failed=1
  fi
done
# libffi.bhaible prints each result twice, from a direct call and through libffi.
for test in testsuite/libffi.bhaible/test-{call,callback}.c; do
  out=$BUILD/tests/$(basename "$test" .c)
  if "$BIN/clang" $CFLAGS -I$BUILD -I$BUILD/include "$test" $BUILD/.libs/libffi.a $LDFLAGS \
       -o "$out.wasm" > "$out.log" 2>&1 &&
     node testsuite/wasi/run.mjs "$out.wasm" > "$out.out" 2>> "$out.log" &&
     [ -z "$(LC_ALL=C uniq -u "$out.out")" ]; then
    echo "PASS: $test"
  else
    echo "FAIL: $test"
    failed=1
  fi
done
exit $failed
