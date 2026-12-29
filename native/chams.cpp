#include <android/log.h>
#include <dlfcn.h>
#include <jni.h>
#include <cstdint>
#include <cstring>
#include "dobby.h"

#define LOG_TAG "FXCAL"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)

typedef void* Il2CppObject;
typedef void* Il2CppClass;
typedef void* MethodInfo;

static Il2CppObject* (*p_get_class)(Il2CppObject*) = nullptr;
static MethodInfo* (*p_get_method)(Il2CppClass*, const char*, int) = nullptr;
static Il2CppObject* (*p_invoke)(MethodInfo*, Il2CppObject*, void**, Il2CppObject**) = nullptr;
static void* (*p_domain_get)() = nullptr;
static void** (*p_domain_asm)(void*, size_t*) = nullptr;
static Il2CppClass* (*p_class_from_name)(const void*, const char*, const char*) = nullptr;

static bool g_chamsEnabled = true;
static Il2CppObject* g_chamsMat = nullptr;

static void resolve_il2cpp() {
    void* h = dlopen("libil2cpp.so", RTLD_NOW);
    if (!h) return;
    p_get_class = (decltype(p_get_class))dlsym(h, "il2cpp_object_get_class");
    p_get_method = (decltype(p_get_method))dlsym(h, "il2cpp_class_get_method_from_name");
    p_invoke = (decltype(p_invoke))dlsym(h, "il2cpp_runtime_invoke");
    p_domain_get = (decltype(p_domain_get))dlsym(h, "il2cpp_domain_get");
    p_domain_asm = (decltype(p_domain_asm))dlsym(h, "il2cpp_domain_get_assemblies");
    p_class_from_name = (decltype(p_class_from_name))dlsym(h, "il2cpp_class_from_name");
}

static Il2CppClass* find_class(const char* ns, const char* name) {
    if (!p_domain_get || !p_domain_asm || !p_class_from_name) return nullptr;
    void* domain = p_domain_get();
    size_t count = 0;
    void** assemblies = p_domain_asm(domain, &count);
    if (!assemblies || count == 0) return nullptr;
    for (size_t i = 0; i < count; i++) {
        Il2CppClass* c = p_class_from_name(assemblies[i], ns, name);
        if (c) return c;
    }
    return nullptr;
}

static Il2CppObject* create_chams_material() {
    Il2CppClass* shaderClass = find_class("UnityEngine", "Shader");
    if (!shaderClass) return nullptr;
    MethodInfo* find = p_get_method(shaderClass, "Find", 1);
    if (!find) return nullptr;
    void* args[1] = { (void*)"Unlit/Color" };
    Il2CppObject* shader = p_invoke(find, nullptr, args, nullptr);
    if (!shader) return nullptr;

    Il2CppClass* matClass = find_class("UnityEngine", "Material");
    if (!matClass) return nullptr;
    MethodInfo* ctor = p_get_method(matClass, ".ctor", 1);
    if (!ctor) return nullptr;
    void* matArgs[1] = { shader };
    Il2CppObject* mat = p_invoke(ctor, nullptr, matArgs, nullptr);
    if (!mat) return nullptr;

    MethodInfo* setInt = p_get_method(matClass, "SetInt", 2);
    if (setInt) {
        int always = 8;
        void* a1[2] = { (void*)"_ZTest", &always };
        p_invoke(setInt, mat, a1, nullptr);
        int off = 0;
        void* a2[2] = { (void*)"_ZWrite", &off };
        p_invoke(setInt, mat, a2, nullptr);
    }
    return mat;
}

static void apply_chams(Il2CppObject* renderer) {
    if (!renderer || !p_get_class) return;
    if (!g_chamsMat) g_chamsMat = create_chams_material();
    if (!g_chamsMat) return;
    Il2CppClass* cls = p_get_class(renderer);
    MethodInfo* m = p_get_method(cls, "set_material", 1);
    if (!m) return;
    void* args[1] = { g_chamsMat };
    p_invoke(m, renderer, args, nullptr);
}

// хук: set_CharacterRenderer(void*, SkinnedMeshRenderer) — RVA из дампа
static void* hook_set_character_renderer(void* self, Il2CppObject* renderer) {
    if (g_chamsEnabled) apply_chams(renderer);
    return nullptr;
}

__attribute__((constructor))
static void init() {
    resolve_il2cpp();
    void* base = dlopen("libil2cpp.so", RTLD_NOW);
    if (!base) return;
    // RVA set_CharacterRenderer (из dump.cs) — уточнить по дампу
    void* target = (void*)((uintptr_t)base + 0xAA3AEFC);
    DobbyHook(target, (void*)hook_set_character_renderer, nullptr);
}
