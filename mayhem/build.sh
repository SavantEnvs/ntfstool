#!/usr/bin/env bash
#
# mayhem/build.sh — build ntfstool's image-parsing library (Drive/, NTFS/, Utils/, Compression/)
# for Linux and link the fuzz harness, its standalone reproducer and the selftest.
#
# Upstream builds only with MSVC (NTFS.sln). The Linux build uses a Win32 compatibility layer in
# mayhem/compat/ (types, file I/O over POSIX fds; device, volume-enumeration and identity APIs fail
# cleanly), compiles with -fshort-wchar so wchar_t is UTF-16 like on Windows (NTFS names are cast to
# PWCHAR upstream) and -fms-extensions/-fdelayed-template-parsing for MSVC-isms. No upstream file is
# modified. cppcoro (header-only, a vcpkg dependency upstream) comes from /opt/toolchains/deps.
set -euo pipefail

[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${STANDALONE_FUZZ_MAIN:=/opt/mayhem/StandaloneFuzzTargetMain.c}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${CPPCORO_INCLUDE:=/opt/toolchains/deps/cppcoro-8642e98/src/include}"

SRC="${SRC:-/mayhem}"
cd "$SRC"

LIB_SOURCES=(
  Sources/Drive/reader.cpp Sources/Drive/disk.cpp Sources/Drive/volume.cpp Sources/Drive/virtual_disk.cpp
  Sources/NTFS/ntfs_reader.cpp Sources/NTFS/ntfs_explorer.cpp Sources/NTFS/ntfs_mft.cpp
  Sources/NTFS/ntfs_mft_record.cpp Sources/NTFS/ntfs_index_entry.cpp
  Sources/Utils/utils.cpp Sources/Utils/constant_names.cpp
  Sources/Compression/lznt1.cpp Sources/Compression/xpress.cpp Sources/Compression/lzx.cpp
  mayhem/compat/win_compat.cpp
)
# The command layer behind the CLI target (image-reading commands only).
CLI_SOURCES=(
  Sources/options.cpp Sources/Commands/commands.cpp Sources/Commands/command_help.cpp
  Sources/Commands/command_vbr.cpp Sources/Commands/command_mbr.cpp Sources/Commands/command_gpt.cpp
  Sources/Commands/command_mft.record.cpp Sources/Commands/command_mft.btree.cpp
  Sources/Commands/command_logfile.dump.cpp Sources/Commands/command_mft.dump.cpp
  Sources/Commands/command_streams.cpp Sources/Commands/command_undelete.cpp
  Sources/Commands/command_shadow.cpp
  Sources/Commands/command_bitlocker.info.cpp Sources/Commands/command_bitlocker.fve.cpp
  Sources/Bitlocker/bitlocker.cpp Sources/Bitlocker/recovery.cpp Sources/Bitlocker/password.cpp
  Sources/Bitlocker/bek.cpp Sources/Bitlocker/unprotected.cpp Sources/Bitlocker/decryption.cpp
  Sources/Utils/table.cpp Sources/Utils/index_details.cpp Sources/Utils/btree.cpp
  Sources/Utils/csv_file.cpp Sources/Utils/json_file.cpp Sources/Utils/path_finder.cpp Sources/Utils/zone_identifier.cpp
)
COMMON_FLAGS=(-std=c++20 -fshort-wchar -include mayhem/compat/wchar16.h -include mayhem/compat/Utils.h -D_GLIBCXX_ASSERTIONS -fms-extensions -fdeclspec -fdelayed-template-parsing
  -Wno-everything -Wno-error -I mayhem/compat -I Sources -I /opt/toolchains/deps/distorm-3.5.2b/include -I "$CPPCORO_INCLUDE")
LIBS=(/opt/toolchains/deps/distorm-3.5.2b/lib/libdistorm3.a -lssl -lcrypto)

# build_lib <cxx> <outdir> <flags...>: compile every library (+ EXTRA_SOURCES) source into <outdir>/*.o (make-like: only
# what is out of date is rebuilt, so re-running on a built tree is cheap and idempotent).
build_lib() {
  local cxx="$1" out="$2"; shift 2
  mkdir -p "$out"
  local f obj
  for f in "${LIB_SOURCES[@]}" "${EXTRA_SOURCES[@]}"; do
    obj="$out/$(echo "$f" | tr '/' '_').o"
    printf '%s\0%s\0' "$f" "$obj"
  done | xargs -0 -n 2 -P "$MAYHEM_JOBS" sh -c '"$0" "$@"' "$SRC/mayhem/compile1.sh" "$cxx" "${COMMON_FLAGS[*]} $*"
}

# 1) Sanitized + DWARF-3 build of the library and the harness.
FUZZ_FLAGS="$SANITIZER_FLAGS $DEBUG_FLAGS"
EXTRA_SOURCES=()
# SanCov counters (-fsanitize=fuzzer-no-link) go on every object that libFuzzer drives; the link line adds the engine.
FUZZ_COMPILE_FLAGS="$FUZZ_FLAGS -fsanitize=fuzzer-no-link"
build_lib "$CXX" mayhem/build/fuzz $FUZZ_COMPILE_FLAGS
$CXX "${COMMON_FLAGS[@]}" $FUZZ_FLAGS -c mayhem/lsan_off.cc -o mayhem/build/fuzz/lsan_off.o
$CC $FUZZ_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o mayhem/build/fuzz/standalone_main.o
$CXX "${COMMON_FLAGS[@]}" $FUZZ_COMPILE_FLAGS -c mayhem/fuzz_ntfs_image.cpp -o mayhem/build/fuzz/fuzz_ntfs_image.o
$CXX $FUZZ_FLAGS $LIB_FUZZING_ENGINE mayhem/build/fuzz/fuzz_ntfs_image.o mayhem/build/fuzz/lsan_off.o \
  mayhem/build/fuzz/Sources_*.o mayhem/build/fuzz/mayhem_*.o "${LIBS[@]}" -o /mayhem/fuzz_ntfs_image
$CXX $FUZZ_FLAGS mayhem/build/fuzz/fuzz_ntfs_image.o mayhem/build/fuzz/standalone_main.o mayhem/build/fuzz/lsan_off.o \
  mayhem/build/fuzz/Sources_*.o mayhem/build/fuzz/mayhem_*.o "${LIBS[@]}" -o /mayhem/fuzz_ntfs_image-standalone

# 2) The CLI (file-input target, one Mayhemfile per command): library + command layer built with
#    afl-clang-fast++ so Mayhem gets edge coverage (`afl: true`); same sanitizer and debug flags.
EXTRA_SOURCES=("${CLI_SOURCES[@]}")
build_lib afl-clang-fast++ mayhem/build/afl $FUZZ_FLAGS
afl-clang-fast++ "${COMMON_FLAGS[@]}" $FUZZ_FLAGS -c mayhem/lsan_off.cc -o mayhem/build/afl/lsan_off.o
afl-clang-fast++ "${COMMON_FLAGS[@]}" $FUZZ_FLAGS -c mayhem/ntfstool_cli.cpp -o mayhem/build/afl/ntfstool_cli.o
afl-clang-fast++ $FUZZ_FLAGS mayhem/build/afl/ntfstool_cli.o mayhem/build/afl/lsan_off.o \
  mayhem/build/afl/Sources_*.o mayhem/build/afl/mayhem_*.o "${LIBS[@]}" -o /mayhem/ntfstool_cli

# 3) Selftest with normal flags (no sanitizers), run by mayhem/test.sh.
EXTRA_SOURCES=()
build_lib "$CXX" mayhem/build/test -O1 $COVERAGE_FLAGS
$CXX "${COMMON_FLAGS[@]}" -O1 $COVERAGE_FLAGS mayhem/ntfs_selftest.cpp mayhem/build/test/Sources_*.o \
  mayhem/build/test/mayhem_*.o "${LIBS[@]}" -o mayhem/build/ntfs_selftest
