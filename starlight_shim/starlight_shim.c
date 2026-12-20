#include <android/log.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdint.h>

#define LOG_TAG "StarlightShim"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO,  LOG_TAG, __VA_ARGS__)
#define LOGW(...) __android_log_print(ANDROID_LOG_WARN,  LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

typedef int (*dobby_hook_fn)(void* address, void* fake_func, void** out_origin_func);
typedef int (*dobby_destroy_fn)(void* address);

static pthread_mutex_t g_init_mutex = PTHREAD_MUTEX_INITIALIZER;
static int g_dobby_loaded = 0;
static dobby_hook_fn g_dobby_hook = NULL;
static dobby_destroy_fn g_dobby_destroy = NULL;

static void ensure_dobby(void) {
    pthread_mutex_lock(&g_init_mutex);
    if (!g_dobby_loaded) {
        g_dobby_loaded = 1;
        void* handle = dlopen("libdobby.so", RTLD_NOW);
        if (!handle) {
            LOGE("dlopen(libdobby.so) fallo: %s", dlerror());
        } else {
            g_dobby_hook = (dobby_hook_fn)dlsym(handle, "DobbyHook");
            g_dobby_destroy = (dobby_destroy_fn)dlsym(handle, "DobbyDestroy");
            LOGI("Dobby cargado: hook=%p destroy=%p", (void*)g_dobby_hook, (void*)g_dobby_destroy);
        }
    }
    pthread_mutex_unlock(&g_init_mutex);
}

__attribute__((visibility("default")))
void write_log(const char* message) {
    if (message && message[0] != '\0') {
        LOGI("%s", message);
    }
}

__attribute__((visibility("default")))
void init_bridge_helper(const char* bridgeLibPath) {
    LOGI("init_bridge_helper: %s", bridgeLibPath ? bridgeLibPath : "(null)");
    ensure_dobby();
}

__attribute__((visibility("default")))
void* hook(void* target, void* detour, int8_t specialReturnBuffer) {
    if (!target || !detour) {
        LOGW("hook con puntero nulo: target=%p detour=%p", target, detour);
        return NULL;
    }
    ensure_dobby();
    if (!g_dobby_hook) {
        LOGE("DobbyHook no disponible para target=%p", target);
        return NULL;
    }
    if (specialReturnBuffer != 0) {
        LOGW("specialReturnBuffer=true en target=%p (sin adaptador x8)", target);
    }
    void* orig = NULL;
    int rc = g_dobby_hook(target, detour, &orig);
    if (rc != 0 || !orig) {
        LOGE("DobbyHook fallo rc=%d target=%p orig=%p", rc, target, orig);
        return NULL;
    }
    LOGI("DobbyHook OK target=%p detour=%p orig=%p", target, detour, orig);
    return orig;
}

__attribute__((visibility("default")))
void unhook(void* target) {
    if (!target) return;
    ensure_dobby();
    if (g_dobby_destroy) {
        int rc = g_dobby_destroy(target);
        LOGI("DobbyDestroy target=%p rc=%d", target, rc);
    }
}

__attribute__((visibility("default")))
void set_loading(int8_t loading) {
    LOGI("set_loading: %d", (int)loading);
}

__attribute__((visibility("default")))
void set_loading_text(const char* text) {
    LOGI("set_loading_text: %s", text ? text : "(null)");
}

__attribute__((visibility("default")))
void set_loading_count(int32_t count) {
    LOGI("set_loading_count: %d", count);
}

__attribute__((visibility("default")))
void increment_loading(void) {
    LOGI("increment_loading");
}

__attribute__((visibility("default")))
int8_t refresh_mod_integrity_baseline(void) {
    LOGI("refresh_mod_integrity_baseline -> 1");
    return 1;
}

__attribute__((visibility("default")))
const char* get_repository_mod_allowlist(void) {
    return "";
}

__attribute__((visibility("default")))
void create_alert(const char* title, const char* message) {
    LOGE("[ALERT] %s: %s", title ? title : "(sin titulo)", message ? message : "(sin mensaje)");
}
