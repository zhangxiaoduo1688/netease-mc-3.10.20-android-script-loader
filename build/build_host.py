#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""用 Android NDK 编译 libscripthost.so (arm64-v8a)。

通过环境变量 NDK 指向 NDK 根目录。
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NDK = os.environ.get('NDK')
if not NDK:
    sys.exit('set the NDK environment variable to your Android NDK root')
BIN = os.path.join(NDK, 'toolchains', 'llvm', 'prebuilt', 'windows-x86_64', 'bin')
CXX = os.path.join(BIN, 'clang++.exe')
SYS = os.path.join(NDK, 'toolchains', 'llvm', 'prebuilt', 'windows-x86_64', 'sysroot')

SRC = os.path.join(ROOT, 'src')
OBJ = os.path.join(ROOT, 'obj')
OUT = os.path.join(ROOT, 'libscripthost.so')
TARGET = '--target=aarch64-linux-android26'


def run(args):
    print(' '.join(args))
    r = subprocess.run(args, capture_output=True)
    if r.returncode != 0:
        sys.stdout.write(r.stdout.decode('utf-8', 'replace'))
        sys.stdout.write(r.stderr.decode('utf-8', 'replace'))
        sys.exit(1)


def main():
    os.makedirs(OBJ, exist_ok=True)
    host_o = os.path.join(OBJ, 'script_host.o')
    run([CXX, TARGET, '--sysroot=' + SYS, '-I', SRC,
         '-O2', '-fPIC', '-static-libstdc++', '-fvisibility=hidden',
         '-c', os.path.join(SRC, 'script_host.cpp'), '-o', host_o])
    run([CXX, TARGET, '--sysroot=' + SYS, '-shared', '-fPIC', '-static-libstdc++',
         '-Wl,--gc-sections', '-Wl,--strip-all', '-o', OUT, host_o,
         '-llog', '-landroid', '-ldl'])
    print('OK', OUT, os.path.getsize(OUT))


if __name__ == '__main__':
    main()
