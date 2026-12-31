#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
triplet=x86_64-w64-mingw32
mkdir -p build
flags=(-std=c++17 -DWIN32 -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -DUNICODE -D_UNICODE -DNOMINMAX -I. -O2 -Wall -ffunction-sections -fdata-sections)
for f in Native/Core/*.cpp encrypt/{md4,md5,sha1}.cpp App.cpp; do
 o=build/$(basename "${f%.cpp}").o
 "$triplet-g++" "${flags[@]}" -c "$f" -o "$o"
done
"$triplet-windres" App.rc -O coff -o build/resources.o
"$triplet-g++" -static -s -municode -mwindows -Wl,--no-insert-timestamp,--gc-sections,--dynamicbase,--nxcompat,--high-entropy-va build/{App,Session,Socket,md4,md5,sha1,resources}.o -o "build/JLU Campus.exe" -lws2_32 -liphlpapi -lcomctl32 -lgdiplus -lgdi32 -ldwmapi -luser32 -lshell32 -lshlwapi -lole32 -ladvapi32 -luuid
