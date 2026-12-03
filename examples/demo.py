# -*- coding: utf-8 -*-
"""示例 Python 脚本（网易《我的世界》中国版 3.10.20 Android 客户端）。

复制到 <base>/Python/ 后调用 nativeRun("python", "demo.py")。
脚本运行在宿主 App 已加载的 Python 解释器内，
该解释器提供的任何模块（例如客户端自带的插件 API）都可以直接 import。
"""
import os
import time

BASE = os.path.dirname(os.path.abspath(__file__))


def _log(msg):
    try:
        with open(os.path.join(BASE, "..", "log.log"), "ab") as f:
            f.write(("[py] %s\n" % msg).encode("utf-8"))
    except Exception:
        pass


def main():
    _log("demo.py 开始")
    # 这里可以 import 宿主解释器提供的任意模块，例如：
    #   import <客户端插件 API>
    _log("demo.py 结束于 %s" % time.strftime("%H:%M:%S"))


main()
