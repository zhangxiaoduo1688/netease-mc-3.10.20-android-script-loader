#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""下载并解压 Duktape 2.7.0 到 third_party/duktape。"""
import os
import tarfile
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TP = os.path.join(ROOT, 'third_party')
URL = 'https://duktape.org/duktape-2.7.0.tar.xz'
TAR = os.path.join(TP, 'duktape-2.7.0.tar.xz')


def main():
    os.makedirs(TP, exist_ok=True)
    if not os.path.isfile(TAR) or os.path.getsize(TAR) < 1000000:
        print('downloading', URL)
        with urllib.request.urlopen(URL, timeout=120) as r, open(TAR, 'wb') as f:
            f.write(r.read())
    print('extracting')
    with tarfile.open(TAR, 'r:xz') as t:
        t.extractall(TP)
    src = os.path.join(TP, 'duktape-2.7.0')
    print('duktape ready at', src)
    print('expected:', os.path.join(src, 'src-noline', 'duktape.c'))


if __name__ == '__main__':
    main()
