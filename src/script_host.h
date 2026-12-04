#ifndef SCRIPT_HOST_H
#define SCRIPT_HOST_H

/*
 * com.scriptloader.ScriptHost
 * 网易《我的世界》中国版 3.10.20 (Android) Python 脚本加载模块。
 *
 * JNI 接口：
 *   static native void   nativeSetBase(String baseDir)        // 创建 <base>/Python/
 *   static native int    nativeRun(String kind, String name)  // kind = "python"
 *   static native void   nativeSetEnabled(String kind, boolean on)
 *   static native String nativeDirectory(String kind)         // -> <base>/Python
 */

#define SCRIPT_HOST_JNI_CLASS "com.scriptloader.ScriptHost"

#endif /* SCRIPT_HOST_H */
