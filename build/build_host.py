#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""用 Android NDK 编译 libscripthost.so(arm64-v8a)。

通过环境变量 NDK 指向 NDK 根目录，需要：
  third_party/duktape/src-noline/{duktape.c,duktape.h,duk_config.h}
先运行 scripts/fetch_duktape.py。
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NDK = os.environ.get('NDK')
if not NDK:
    sys.exit('set the NDK environment variable to your Android NDK root')
BIN = os.path.join(NDK, 'toolchains', 'llvm', 'prebuilt', 'windows-x86_64', 'bin')
CC = os.path.join(BIN, 'clang.exe')
CXX = os.path.join(BIN, 'clang++.exe')
SYS = os.path.join(NDK, 'toolchains', 'llvm', 'prebuilt', 'windows-x86_64', 'sysroot')

DUK = os.path.join(ROOT, 'third_party', 'duktape', 'src-noline')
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
    if not os.path.isfile(os.path.join(DUK, 'duktape.c')):
        sys.exit('duktape missing; run scripts/fetch_duktape.py')
    duk_o = os.path.join(OBJ, 'duktape.o')
    host_o = os.path.join(OBJ, 'script_host.o')
    run([CC, TARGET, '--sysroot=' + SYS, '-I', DUK, '-O2', '-fPIC', '-fno-exceptions',
         '-c', os.path.join(DUK, 'duktape.c'), '-o', duk_o])
    run([CXX, TARGET, '--sysroot=' + SYS, '-I', DUK, '-I', os.path.join(ROOT, 'src'),
         '-O2', '-fPIC', '-static-libstdc++', '-fvisibility=hidden',
         '-c', os.path.join(ROOT, 'src', 'script_host.cpp'), '-o', host_o])
    run([CXX, TARGET, '--sysroot=' + SYS, '-shared', '-fPIC', '-static-libstdc++',
         '-Wl,--gc-sections', '-Wl,--strip-all', '-o', OUT, host_o, duk_o,
         '-llog', '-landroid', '-ldl'])
    print('OK', OUT, os.path.getsize(OUT))


if __name__ == '__main__':
    main()
#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""用 Android NDK 编译 libscripthost.so (arm64-v8a)。

通过环境变量 NDK 指向 NDK 根目录，需要：
  third_party/duktape/src-noline/{duktape.c,duktape.h,duk_config.h}
先运行 scripts/fetch_duktape.py。
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NDK = os.environ.get('NDK')
if not NDK:
    sys.exit('set the NDK environment variable to your Android NDK root')
BIN = os.path.join(NDK, 'toolchains', 'llvm', 'prebuilt', 'windows-x86_64', 'bin')
CC = os.path.join(BIN, 'clang.exe')
CXX = os.path.join(BIN, 'clang++.exe')
SYS = os.path.join(NDK, 'toolchains', 'llvm', 'prebuilt', 'windows-x86_64', 'sysroot')

DUK = os.path.join(ROOT, 'third_party', 'duktape', 'src-noline')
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
    if not os.path.isfile(os.path.join(DUK, 'duktape.c')):
        sys.exit('duktape missing; run scripts/fetch_duktape.py')
    duk_o = os.path.join(OBJ, 'duktape.o')
    host_o = os.path.join(OBJ, 'script_host.o')
    run([CC, TARGET, '--sysroot=' + SYS, '-I', DUK, '-O2', '-fPIC', '-fno-exceptions',
         '-c', os.path.join(DUK, 'duktape.c'), '-o', duk_o])
    run([CXX, TARGET, '--sysroot=' + SYS, '-I', DUK, '-I', os.path.join(ROOT, 'src'),
         '-O2', '-fPIC', '-static-libstdc++', '-fvisibility=hidden',
         '-c', os.path.join(ROOT, 'src', 'script_host.cpp'), '-o', host_o])
    run([CXX, TARGET, '--sysroot=' + SYS, '-shared', '-fPIC', '-static-libstdc++',
         '-Wl,--gc-sections', '-Wl,--strip-all', '-o', OUT, host_o, duk_o,
         '-llog', '-landroid', '-ldl'])
    print('OK', OUT, os.path.getsize(OUT))


if __name__ == '__main__':
    main()
#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""用 Android NDK 编译 libscripthost.so（arm64-v8a）。

通过环境变量 NDK 指向 NDK 根目录，需要：
  third_party/duktape/src-noline/{duktape.c,duktape.h,duk_config.h}
先运行 scripts/fetch_duktape.py。
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NDK = os.environ.get('NDK')
if not NDK:
    sys.exit('set the NDK environment variable to your Android NDK root')
BIN = os.path.join(NDK, 'toolchains', 'llvm', 'prebuilt', 'windows-x86_64', 'bin')
CC = os.path.join(BIN, 'clang.exe')
CXX = os.path.join(BIN, 'clang++.exe')
SYS = os.path.join(NDK, 'toolchains', 'llvm', 'prebuilt', 'windows-x86_64', 'sysroot')

DUK = os.path.join(ROOT, 'third_party', 'duktape', 'src-noline')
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
    if not os.path.isfile(os.path.join(DUK, 'duktape.c')):
        sys.exit('duktape missing; run scripts/fetch_duktape.py')
    duk_o = os.path.join(OBJ, 'duktape.o')
    host_o = os.path.join(OBJ, 'script_host.o')
    run([CC, TARGET, '--sysroot=' + SYS, '-I', DUK, '-O2', '-fPIC', '-fno-exceptions',
         '-c', os.path.join(DUK, 'duktape.c'), '-o', duk_o])
    run([CXX, TARGET, '--sysroot=' + SYS, '-I', DUK, '-I', os.path.join(ROOT, 'src'),
         '-O2', '-fPIC', '-static-libstdc++', '-fvisibility=hidden',
         '-c', os.path.join(ROOT, 'src', 'script_host.cpp'), '-o', host_o])
    run([CXX, TARGET, '--sysroot=' + SYS, '-shared', '-fPIC', '-static-libstdc++',
         '-Wl,--gc-sections', '-Wl,--strip-all', '-o', OUT, host_o, duk_o,
         '-llog', '-landroid', '-ldl'])
    print('OK', OUT, os.path.getsize(OUT))


if __name__ == '__main__':
    main()
#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""用 Android NDK 编译 libscripthost.soo܈arm64-v8a）。

通过环境变量 NDK 指向 NDK 根目录，需要：
  third_party/duktape/src-noline/{duktape.c,duktape.h,duk_config.h}
先运行 scripts/fetch_duktape.py。
"""
import os
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NDK = os.environ.get('NDK')
if not NDK:
    sys.exit('set the NDK environment variable to your Android NDK root')
BIN = os.path.join(NDK, 'toolchains', 'llvm', 'prebuilt', 'windows-x86_64', 'bin')
CC = os.path.join(BIN, 'clang.exe')
CXX = os.path.join(BIN, 'clang++.exe')
SYS = os.path.join(NDK, 'toolchains', 'llvm', 'prebuilt', 'windows-x86_64', 'sysroot')

DUK = os.path.join(ROOT, 'third_party', 'duktape', 'src-noline')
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
    if not os.path.isfile(os.path.join(DUK, 'duktape.c')):
        sys.exit('duktape missing; run scripts/fetch_duktape.py')
    duk_o = os.path.join(OBJ, 'duktape.o')
    host_o = os.path.join(OBJ, 'script_host.o')
    run([CC, TARGET, '--sysroot=' + SYS, '-I', DUK, '-O2', '-fPIC', '-fno-exceptions',
         '-c', os.path.join(DUK, 'duktape.c'), '-o', duk_o])
    run([CXX, TARGET, '--sysroot=' + SYS, '-I', DUK, '-I', os.path.join(ROOT, 'src'),
         '-O2', '-fPIC', '-static-libstdc++', '-fvisibility=hidden',
         '-c', os.path.join(ROOT, 'src', 'script_host.cpp'), '-o', host_o])
    run([CXX, TARGET, '--sysroot=' + SYS, '-shared', '-fPIC', '-static-libstdc++',
         '-Wl,--gc-sections', '-Wl,--strip-all', '-o', OUT, host_o, duk_o,
         '-llog', '-landroid', '-ldl'])
    print('OK', OUT, os.path.getsize(OUT))


if __name__ == '__main__':
    main()
