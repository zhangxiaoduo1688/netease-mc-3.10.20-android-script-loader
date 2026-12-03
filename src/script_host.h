#ifndef SCRIPT_HOST_H
#define SCRIPT_HOST_H

#include <jni.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Native capability callbacks. Register them once from your host module.
 * Any callback may be NULL; missing ones degrade gracefully.
 *
 *   ready()                     -> non-zero if your offset table is ready
 *   version()                   -> version string (static lifetime)
 *   pos_json()                  -> {"has":bool,"x":..,"y":..,"z":..}
 *   toast(const char*)          -> show a toast
 *   chat(const char*)           -> send/handle a chat line
 *   nearby_json(radius, filter) -> [{"name":"..","dist":..}, ...]
 *   attack(const char* name)    -> attack entity by name
 *   swing()                     -> swing hand
 */
typedef struct ScriptCaps {
    int         (*ready)(void);
    const char* (*version)(void);
    const char* (*pos_json)(void);
    void        (*toast)(const char*);
    void        (*chat)(const char*);
    const char* (*nearby_json)(int radius, const char* filter);
    void        (*attack)(const char* name);
    void        (*swing)(void);
} ScriptCaps;

/* Optional: register caps from native code (not required when using JNI). */
void ScriptHost_SetCaps(const ScriptCaps* caps);

#ifdef __cplusplus
}
#endif

/*
 * JNI surface (class com.scriptloader.ScriptHost):
 *
 *   nativeSetBase(String baseDir)
 *   nativeRun(String kind, String name)      kind = "python" | "javascript"
 *   nativeSetEnabled(String kind, boolean on)
 *   nativeDirectory(String kind) -> String
 *   nativeSetCaps(long ready, long version, long pos, long toast,
 *                 long chat, long nearby, long attack, long swing)
 */
#endif /* SCRIPT_HOST_H */
