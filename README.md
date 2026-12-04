# 网易《我的世界》中国版 3.10.20（Android）Python 脚本加载

面向 **网易《我的世界》中国版 3.10.20 安卓客户端** 的原生脚本加载模块（JNI）。
从脚本目录读取 `.py` 文件，交给客户端进程内已加载的 CPython 解释器执行。

- **运行时**：不引入额外引擎，直接复用当前进程里的 CPython
  （通过 `dlsym` 解析 `PyRun_SimpleFile` / `PyRun_SimpleString`）；进程内没有 Python 运行时则返回错误码。
- **能力**：脚本可以 `import` 宿主解释器提供的任何模块（例如客户端自带的插件 API）。
- **目录**：脚本放在 `<base>/Python/`，日志写入 `<base>/log.log`。

> 本仓库不含任何账号、服务器地址、密钥、设备标识或游戏资源；
> 脚本目录与可用的模块均由宿主 App 提供。

## 目录结构

```
src/script_host.cpp   # 实现
src/script_host.h     # JNI 接口说明
build/build_host.py   # NDK 编译脚本 -> libscripthost.so
examples/demo.py
```

## 编译

```bash
NDK=/path/to/android-ndk python build/build_host.py
# 产物：libscripthost.so (arm64-v8a)
```

`build_host.py` 默认按 Windows 版 NDK 目录查找 clang，其他平台请自行调整 `BIN` / `SYS` 路径。

## 接入

Java 类 `com.scriptloader.ScriptHost`：

```java
static { System.loadLibrary("scripthost"); }
static native void   nativeSetBase(String baseDir);
static native int    nativeRun(String kind, String name); // kind 固定为 "python"
static native void   nativeSetEnabled(String kind, boolean on);
static native String nativeDirectory(String kind);
```

典型调用：

```java
ScriptHost.nativeSetBase(getFilesDir() + "/ScriptHost"); // 自动创建 Python/
ScriptHost.nativeSetEnabled("python", true);
ScriptHost.nativeRun("python", "demo.py");
```

`nativeRun` 返回值：`0` 成功，`-1` 文件不存在，`-2` kind 不是 `python`，`-3` 进程内没有 Python 运行时，`-4` 已被禁用。

如需更换 JNI 包名，替换 `script_host.cpp` 中的 `com_scriptloader_ScriptHost_` 前缀即可。

## 说明

- 脚本按文件绝对路径执行，`__file__` 指向 `<base>/Python/<name>`。
- 执行期间持有互斥锁，避免并发调用同一套 CPython。
- 异常由 CPython 自身打印到 logcat；脚本也可自行写 `<base>/log.log`。

## 许可证

MIT，见 `LICENSE`。
