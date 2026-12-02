#!/bin/sh
set -e
cd "$(dirname "$0")"
llvm-dlltool -m i386:x86-64 -d kernel32.def -l kernel32.lib
llvm-dlltool -m i386:x86-64 -d user32.def -l user32.lib
clang --target=x86_64-pc-windows-msvc -O2 -c -ffreestanding -fno-stack-protector -fno-exceptions -fno-rtti -fasynchronous-unwind-tables -fno-builtin -mno-stack-arg-probe -Wall pmags.cpp -o pmags.obj
lld-link /DLL /NODEFAULTLIB /ENTRY:DllMain /SUBSYSTEM:WINDOWS /OUT:GH0ST_PersistentMags.asi pmags.obj kernel32.lib user32.lib
ls -la GH0ST_PersistentMags.asi
