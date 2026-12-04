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
