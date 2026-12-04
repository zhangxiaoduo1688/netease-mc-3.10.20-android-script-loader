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

`build_host.py` 默认按 Windows 版 NDK 目录查找 clang，其他平台请自行调敔 `BIN` / `SYS` 路径。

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

MIT，见 `LICENSE`。# 网易《我的世界》中国版 3.10.20（Android）Python 脚本加载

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
# 网易《我的世界》中国版 3.10.20（Android）JS / Python 脚本加载

面向 **网易《我的世界》中国版 3.10.20 安卓客户端** 的原生脚本加载模块（JNI）。
从脚本目录读取 `.js` / `.py` 文件并执行，提供统一的 `ScriptHost` API 和 `console` 日志寺象。

- **JavaScript**：内置 [Duktape 2.7.0](https://duktape.org/)（ES5.1），不依赖外部 JS 引擎。
- **Python**：复用当前进程中已加载的 CPython（网易客户端自带的解释器），
  通过 `dlsym` 动态解析 `PyRun_SimpleString` / `PyRun_SimpleFile`；进程内没有 Python 运行时则返回错误码。
- **原生能力**（`ScriptHost.*`）由宿主注入回调：坐标、附近实体、攻击、挥手、Toast、聊天、偏移表就绪状态。

> 本仓库不含任何账号、服务器地址、密钥、设备标识或游戏资源；
> 脚本目录与能力回调均由宿主 App 提供。

## 目录结构

```
src/script_host.cpp      # 实现
src/script_host.h        # 回调契约
build/build_host.py      # NDK 编译脚本 -> libscripthost.so
scripts/fetch_duktape.py # 下载 Duktape 2.7.0 到 third_party/
examples/demo.js
examples/demo.py
```

## 编译

```bash
python scripts/fetch_duktape.py
NDK=/path/to/android-ndk python build/build_host.py
# 产物：libscripthost.so（arm64-v8a）
```

`build_host.py` 默认按 Windows 版 NDK 目录查找 clang，其他平台请自行调整 `BIN` / `SYS` 路径。

## 接入

Java 类 `com.scriptloader.ScriptHost`：

```java
static { System.loadLibrary("scripthost"); }
static native void  nativeSetBase(String baseDir);
static native int   nativeRun(String kind, String name); // "python" | "javascript"
static native void  nativeSetEnabled(String kind, boolean on);
static native String nativeDirectory(String kind);
static native void  nativeSetCaps(long ready, long version, long pos, long toast,
                                  long chat, long nearby, long attack, long swing);
```

典型调用：

```java
ScriptHost.nativeSetBase(getFilesDir() + "/ScriptHost"); // 自动创建 Python/ 和 JavaScript/
ScriptHost.nativeSetEnabled("javascript", true);
ScriptHost.nativeRun("javascript", "demo.js");
```

如需更换 JNI 包名，替换 `script_host.cpp` 中的 `com_scriptloader_` 前缀即可。

## JavaScript 脚本 API

```js
ScriptHost.offsetsReady()        // boolean，偏移表是否就绪
ScriptHost.version()             // string，版本号（默认 3.10.20）
ScriptHost.pos()                 // { has, x, y, z } 玩家坐标
ScriptHost.toast(text)           // 弹出 Toast
ScriptHost.chat(text)            // 发送/处理一条聊天
ScriptHost.nearby(radius, filter) // [{ name, dist }, ...] 附近实体
ScriptHost.attack(name)          // 按名称攻击实体
ScriptHost.swing()               // 挥手
console.log(text)                // 追加写入 <base>/log.log
```

## Python 脚本 API

Python 脚本运行在宿主解释器内，该解释器能 import 的模块（例如客户端自带的插件 API）都可直接使用。
异常会写入 `<base>/log.log`。

## 说明

- `nativeSetCaps` 传入的是 C 函数地址，需由原生侧注册；纯 Java 宿主可通过 JNI 转调或绑定到 Java 方法。
- 任意回调都可以为 `NULL`，缺失时 API 自动降级为安全默认值。
- Duktape 采用 MIT 协议，构建时下载，不在仓库内附带。
- 目录布局：`<base>/Python/`、`<base>/JavaScript/`，日志：`<base>/log.log`。

## 许可证

MIT，见 `LICENSE`。
