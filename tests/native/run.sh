#!/bin/sh
# Native unit test of one or more modules:   sh tests/native/run.sh tests/native/test_lpg.c firmware/red-panel/rp_lpg.c [more .c]
# Compiles with the host clang + the SDK's own vd_* maths (vd_native.c) + libm for the TEST's analysis only.
# Each caller gets its own binary: build/native/<first file's name>. Tests print "PASS"/"FAIL ..." and exit 0 / 1.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; cd "$ROOT"
[ -f tests/native/vd_native.c ] || sh tests/native/mkshim.sh >/dev/null
N=$(basename "$1" .c); mkdir -p build/native
# rp_factory.c loads its project from a generated table of store files (ADR 0026), so it needs rp_store.c, the host's
# store functions and that table. A test gets the TEST project (tests/fixtures/factory, CLAUDE.md rule 1) unless it
# names the factory's own table (build/gen/rp_factory_data.c) itself: only the tests OF the factory content do.
case " $* " in
  *" firmware/red-panel/rp_factory.c "*)
    case " $* " in
      *" build/gen/rp_factory_data.c "*) python3 tools/factory/factory.py build >&2 ;;
      *) python3 tools/factory/factory.py build --data tests/fixtures/factory --out build/gen/test/rp_factory_data.c >&2
         set -- "$@" build/gen/test/rp_factory_data.c ;;
    esac
    case " $* " in *" firmware/red-panel/rp_store.c "*) ;; *) set -- "$@" firmware/red-panel/rp_store.c ;; esac
    set -- "$@" tests/native/host_weak.c ;;
esac
# rp_mascot.c copies pictures from a generated table (ADR 0027). A test gets the TEST pictures (tests/fixtures/art)
# unless it names the shipped table (build/gen/rp_art_data.c) itself: only the test that the shipped art builds does.
case " $* " in
  *" firmware/red-panel/rp_mascot.c "*)
    case " $* " in
      *" build/gen/rp_art_data.c "*) python3 tools/art/art.py build >&2 ;;
      *) python3 tools/art/art.py build --data tests/fixtures/art --out build/gen/test/rp_art_data.c >&2
         set -- "$@" build/gen/test/rp_art_data.c ;;
    esac ;;
esac
# clang where its sanitizer runtime is installed, else gcc (same flags)
CC="${CC:-clang}"; echo "int main(void){return 0;}" > build/native/.probe.c
"$CC" -fsanitize=address,undefined build/native/.probe.c -o build/native/.probe 2>/dev/null || CC=gcc
"$CC" -std=c11 -O2 -g -Wall -Wextra -Wno-unused-parameter -Wno-unused-function -fsanitize=address,undefined -fno-omit-frame-pointer \
  -Isdk/sdk/include -Ifirmware/red-panel -Itests/native -o "build/native/$N" "$@" tests/native/vd_native.c -lm
shift; "build/native/$N"
