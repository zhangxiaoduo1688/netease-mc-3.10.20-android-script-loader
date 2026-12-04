#include <jni.h>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <mutex>
#include <dlfcn.h>
#include <sys/stat.h>
#include <android/log.h>

#define TAG "ScriptHost"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

namespace {

std::string g_base;                 // <.../files/ScriptHost>
std::mutex g_m;
bool g_py_on = true;

void ensure_dir(const std::string& p) { mkdir(p.c_str(), 0755); }

std::string read_file(const std::string& p) {
    FILE* f = fopen(p.c_str(), "rb");
    if (!f) return std::string();
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    std::string s; if (n > 0) { s.resize((size_t)n); fread(&s[0], 1, (size_t)n, f); }
    fclose(f); return s;
}

// ---------------- Python（网易客户端进程内 CPython，dlsym 解析） ----------------
typedef int (*PyRun_SimpleString_t)(const char*);
typedef int (*PyRun_SimpleFile_t)(FILE*, const char*);

static PyRun_SimpleString_t p_PyRunSimple = nullptr;
static PyRun_SimpleFile_t   p_PyRunFile   = nullptr;

static void py_init() {
    if (p_PyRunSimple) return;
    void* h = dlopen("libpython3.so", RTLD_NOW);
    if (!h) h = dlopen("libpython3.11.so", RTLD_NOW);
    if (!h) h = dlopen(nullptr, RTLD_NOW);
    p_PyRunSimple = (PyRun_SimpleString_t)dlsym(h, "PyRun_SimpleString");
    p_PyRunFile   = (PyRun_SimpleFile_t)dlsym(h, "PyRun_SimpleFile");
    LOGI("python bind simple=%p file=%p", (void*)p_PyRunSimple, (void*)p_PyRunFile);
}

static int run_py(const std::string& path, const std::string& code) {
    py_init();
    if (p_PyRunFile) {
        FILE* f = fopen(path.c_str(), "rb");
        if (!f) return -1;
        int rc = p_PyRunFile(f, path.c_str());
        fclose(f);
        return rc;
    }
    if (p_PyRunSimple) return p_PyRunSimple(code.c_str());
    LOGE("python runtime not available");
    return -3;
}

} // namespace

extern "C" {

JNIEXPORT void JNICALL
Java_com_scriptloader_ScriptHost_nativeSetBase(JNIEnv* env, jclass, jstring base) {
    const char* s = base ? env->GetStringUTFChars(base, nullptr) : nullptr;
    if (s) { g_base = s; env->ReleaseStringUTFChars(base, s); }
    if (g_base.empty()) g_base = "/sdcard/ScriptHost";
    ensure_dir(g_base);
    ensure_dir(g_base + "/Python");
}

JNIEXPORT jint JNICALL
Java_com_scriptloader_ScriptHost_nativeRun(JNIEnv* env, jclass, jstring kind, jstring name) {
    if (!kind || !name) return -1;
    const char* k = env->GetStringUTFChars(kind, nullptr);
    const char* n = env->GetStringUTFChars(name, nullptr);
    std::string kind_s = k ? k : "", name_s = n ? n : "";
    if (k) env->ReleaseStringUTFChars(kind, k);
    if (n) env->ReleaseStringUTFChars(name, n);
    if (kind_s != "python" && kind_s != "py") return -2;  // 只支持 Python
    if (!g_py_on) return -4;
    std::string path = g_base + "/Python/" + name_s;
    std::string code = read_file(path);
    if (code.empty()) { LOGE("script not found: %s", path.c_str()); return -1; }
    std::lock_guard<std::mutex> lk(g_m);
    return run_py(path, code);
}

JNIEXPORT void JNICALL
Java_com_scriptloader_ScriptHost_nativeSetEnabled(JNIEnv* env, jclass, jstring kind, jboolean on) {
    if (!kind) return;
    const char* k = env->GetStringUTFChars(kind, nullptr);
    std::string s = k ? k : "";
    if (k) env->ReleaseStringUTFChars(kind, k);
    if (s == "python" || s == "py") g_py_on = on;
}

JNIEXPORT jstring JNICALL
Java_com_scriptloader_ScriptHost_nativeDirectory(JNIEnv* env, jclass, jstring kind) {
    const char* k = kind ? env->GetStringUTFChars(kind, nullptr) : "";
    std::string s = k ? k : "";
    if (k) env->ReleaseStringUTFChars(kind, k);
    return env->NewStringUTF((g_base + (s == "python" || s == "py" ? "/Python" : "")).c_str());
}

} // extern "C"
#include <jni.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <mutex>
#include <dlfcn.h>
#include <unistd.h>
#include <sys/stat.h>
#include <android/log.h>
#include "duktape.h"

#define TAG "ScriptHost"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

namespace {

std::string g_base;                 // <.../files/ScriptHost>
std::mutex g_m;
bool g_js_on = true, g_py_on = true;

struct Caps {
    int        (*ready)();
    const char* (*version)();
    const char* (*pos_json)();                  // {"has":bool,"x":..,"y":..,"z":..}
    void       (*toast)(const char*);
    void       (*chat)(const char*);
    const char* (*nearby_json)(int radius, const char* filter);
    void       (*attack)(const char* name);
    void       (*swing)();
};
Caps g_caps{};

std::string dir_of(const std::string& kind) {
    return g_base + "/" + (kind == "python" || kind == "py" ? "Python" : "JavaScript");
}

void ensure_dir(const std::string& p) { mkdir(p.c_str(), 0755); }

std::string read_file(const std::string& p) {
    FILE* f = fopen(p.c_str(), "rb");
    if (!f) return std::string();
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    std::string s; if (n > 0) { s.resize((size_t)n); fread(&s[0], 1, (size_t)n, f); }
    fclose(f); return s;
}

// ---------------- JS (Duktape) ----------------
duk_context* g_duk = nullptr;

const char* safe_json(const char* p, const char* def) { return p ? p : def; }

// We register functions on a native object `_o`.
static duk_ret_t c_ready(duk_context* c) {
    duk_push_boolean(c, g_caps.ready ? (g_caps.ready() ? 1 : 0) : 0);
    return 1;
}
static duk_ret_t c_version(duk_context* c) {
    duk_push_string(c, g_caps.version ? g_caps.version() : "3.10.20");
    return 1;
}
static duk_ret_t c_pos(duk_context* c) {
    duk_push_string(c, g_caps.pos_json ? g_caps.pos_json() : "{\"has\":false}");
    return 1;
}
static duk_ret_t c_toast(duk_context* c) {
    const char* s = duk_safe_to_string(c, 0);
    if (g_caps.toast) g_caps.toast(s);
    return 0;
}
static duk_ret_t c_chat(duk_context* c) {
    const char* s = duk_safe_to_string(c, 0);
    if (g_caps.chat) g_caps.chat(s);
    return 0;
}
static duk_ret_t c_nearby(duk_context* c) {
    int r = duk_to_int(c, 0);
    const char* f = duk_safe_to_string(c, 1);
    duk_push_string(c, g_caps.nearby_json ? g_caps.nearby_json(r, f) : "[]");
    return 1;
}
static duk_ret_t c_attack(duk_context* c) {
    const char* s = duk_safe_to_string(c, 0);
    if (g_caps.attack) g_caps.attack(s);
    return 0;
}
static duk_ret_t c_swing(duk_context* c) {
    if (g_caps.swing) g_caps.swing();
    return 0;
}
static duk_ret_t c_log(duk_context* c) {
    const char* s = duk_safe_to_string(c, 0);
    FILE* f = fopen((g_base + "/log.log").c_str(), "ab");
    if (f) { fprintf(f, "[js] %s\n", s); fclose(f); }
    LOGI("js: %s", s);
    return 0;
}

static const char* JS_PRELUDE =
    "var ScriptHost = {\n"
    "  offsetsReady: function(){ return _o.ready() !== 0; },\n"
    "  version: function(){ return _o.version(); },\n"
    "  pos: function(){ try { return JSON.parse(_o.pos()); } catch(e){ return {has:false}; } },\n"
    "  toast: function(s){ _o.toast(String(s)); },\n"
    "  chat: function(s){ _o.chat(String(s)); },\n"
    "  nearby: function(r,f){ try { return JSON.parse(_o.nearby(r|0, String(f||''))); } catch(e){ return []; } },\n"
    "  attack: function(n){ _o.attack(String(n)); },\n"
    "  swing: function(){ _o.swing(); }\n"
    "};\n"
    "var console = { log: function(s){ _o.log(String(s)); },\n"
    "                error: function(s){ _o.log('ERR '+String(s)); } };\n";

static void duk_init() {
    if (g_duk) return;
    g_duk = duk_create_heap_default();
    if (!g_duk) { LOGE("duk create failed"); return; }
    duk_push_global_object(g_duk);
    duk_push_object(g_duk);
    duk_push_c_function(g_duk, c_ready, 0);    duk_put_prop_string(g_duk, -2, "ready");
    duk_push_c_function(g_duk, c_version, 0);  duk_put_prop_string(g_duk, -2, "version");
    duk_push_c_function(g_duk, c_pos, 0);      duk_put_prop_string(g_duk, -2, "pos");
    duk_push_c_function(g_duk, c_toast, 1);    duk_put_prop_string(g_duk, -2, "toast");
    duk_push_c_function(g_duk, c_chat, 1);     duk_put_prop_string(g_duk, -2, "chat");
    duk_push_c_function(g_duk, c_nearby, 2);   duk_put_prop_string(g_duk, -2, "nearby");
    duk_push_c_function(g_duk, c_attack, 1);   duk_put_prop_string(g_duk, -2, "attack");
    duk_push_c_function(g_duk, c_swing, 0);    duk_put_prop_string(g_duk, -2, "swing");
    duk_push_c_function(g_duk, c_log, 1);      duk_put_prop_string(g_duk, -2, "log");
    duk_put_prop_string(g_duk, -2, "_o");
    duk_pop(g_duk);
    if (duk_peval_string(g_duk, JS_PRELUDE) != 0) {
        LOGE("prelude: %s", duk_safe_to_string(g_duk, -1));
    }
    duk_pop(g_duk);
}

static int run_js(const std::string& code) {
    std::lock_guard<std::mutex> lk(g_m);
    duk_init();
    if (!g_duk) return -1;
    if (duk_peval_string(g_duk, code.c_str()) != 0) {
        const char* e = duk_safe_to_string(g_duk, -1);
        FILE* f = fopen((g_base + "/log.log").c_str(), "ab");
        if (f) { fprintf(f, "[js-error] %s\n", e); fclose(f); }
        LOGE("js error: %s", e);
        duk_pop(g_duk);
        return -2;
    }
    duk_pop(g_duk);
    return 0;
}

// ---------------- Python (game ModSDK CPython via dlsym) ----------------
typedef int  (*Py_IsInitialized_t)();
typedef int  (*PyRun_SimpleString_t)(const char*);
typedef int  (*PyRun_SimpleFile_t)(FILE*, const char*);
typedef void (*PyGILState_t)();
typedef int  (*Py_GILEnsure_t)();

static PyRun_SimpleString_t p_PyRunSimple = nullptr;
static PyRun_SimpleFile_t   p_PyRunFile   = nullptr;

static void py_init() {
    if (p_PyRunSimple) return;
    void* h = dlopen("libpython3.so", RTLD_NOW);
    if (!h) h = dlopen("libpython3.11.so", RTLD_NOW);
    if (!h) h = dlopen(nullptr, RTLD_NOW);
    p_PyRunSimple = (PyRun_SimpleString_t)dlsym(h, "PyRun_SimpleString");
    p_PyRunFile   = (PyRun_SimpleFile_t)dlsym(h, "PyRun_SimpleFile");
    LOGI("python bind simple=%p file=%p", (void*)p_PyRunSimple, (void*)p_PyRunFile);
}

static int run_py(const std::string& path, const std::string& code) {
    py_init();
    // 允许宿主通过 caps 注入（未定义则用 dlsym 的 CPython）
    if (p_PyRunFile) {
        FILE* f = fopen(path.c_str(), "rb");
        if (!f) return -1;
        int rc = p_PyRunFile(f, path.c_str());
        fclose(f);
        return rc;
    }
    if (p_PyRunSimple) return p_PyRunSimple(code.c_str());
    LOGE("python runtime not available");
    return -3;
}

} // namespace

extern "C" {

// 宿主注入原生能力（由宿主侧实现后注册）
JNIEXPORT void JNICALL
Java_com_scriptloader_script_ScriptHost_nativeSetBase(JNIEnv* env, jclass, jstring base) {
    const char* s = base ? env->GetStringUTFChars(base, nullptr) : nullptr;
    if (s) { g_base = s; env->ReleaseStringUTFChars(base, s); }
    if (g_base.empty()) g_base = "/sdcard/ScriptHost";
    ensure_dir(g_base);
    ensure_dir(g_base + "/Python");
    ensure_dir(g_base + "/JavaScript");
}

JNIEXPORT jint JNICALL
Java_com_scriptloader_script_ScriptHost_nativeRun(JNIEnv* env, jclass, jstring kind, jstring name) {
    if (!kind || !name) return -1;
    const char* k = env->GetStringUTFChars(kind, nullptr);
    const char* n = env->GetStringUTFChars(name, nullptr);
    std::string kind_s = k ? k : "", name_s = n ? n : "";
    if (k) env->ReleaseStringUTFChars(kind, k);
    if (n) env->ReleaseStringUTFChars(name, n);
    bool is_py = (kind_s == "python" || kind_s == "py");
    if (is_py ? !g_py_on : !g_js_on) return -4;
    std::string path = dir_of(kind_s) + "/" + name_s;
    std::string code = read_file(path);
    if (code.empty()) { LOGE("script not found: %s", path.c_str()); return -1; }
    return is_py ? run_py(path, code) : run_js(code);
}

JNIEXPORT void JNICALL
Java_com_scriptloader_script_ScriptHost_nativeSetEnabled(JNIEnv* env, jclass, jstring kind, jboolean on) {
    if (!kind) return;
    const char* k = env->GetStringUTFChars(kind, nullptr);
    std::string s = k ? k : "";
    if (k) env->ReleaseStringUTFChars(kind, k);
    if (s == "python" || s == "py") g_py_on = on; else g_js_on = on;
}

JNIEXPORT jstring JNICALL
Java_com_scriptloader_script_ScriptHost_nativeDirectory(JNIEnv* env, jclass, jstring kind) {
    const char* k = kind ? env->GetStringUTFChars(kind, nullptr) : "";
    std::string s = k ? k : "";
    if (k) env->ReleaseStringUTFChars(kind, k);
    return env->NewStringUTF(dir_of(s).c_str());
}

// 原生侧注册能力（供 C++ 宿主直接调用，不走 JNI）
JNIEXPORT void JNICALL
Java_com_scriptloader_script_ScriptHost_nativeSetCaps(JNIEnv*, jclass,
        jlong ready, jlong version, jlong pos, jlong toast, jlong chat,
        jlong nearby, jlong attack, jlong swing) {
    g_caps.ready = (int(*)())ready;
    g_caps.version = (const char*(*)())version;
    g_caps.pos_json = (const char*(*)())pos;
    g_caps.toast = (void(*)(const char*))toast;
    g_caps.chat = (void(*)(const char*))chat;
    g_caps.nearby_json = (const char*(*)(int, const char*))nearby;
    g_caps.attack = (void(*)(const char*))attack;
    g_caps.swing = (void(*)())swing;
}

} // extern "C"
