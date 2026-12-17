#pragma once
#include <jni.h>
#include <dlfcn.h>
#include <string>

inline JavaVM* LU_GetVM() {
    using Fn = jint (*)(JavaVM**, jsize, jsize*);
    static Fn fn = nullptr;
    if (!fn) {
        fn = (Fn)dlsym(RTLD_DEFAULT, "JNI_GetCreatedJavaVMs");
        if (!fn) if (void* h = dlopen("libnativehelper.so", RTLD_NOW)) fn = (Fn)dlsym(h, "JNI_GetCreatedJavaVMs");
        if (!fn) if (void* h = dlopen("libart.so", RTLD_NOW)) fn = (Fn)dlsym(h, "JNI_GetCreatedJavaVMs");
    }
    if (!fn) return nullptr;
    JavaVM* vm = nullptr; jsize n = 0;
    if (fn(&vm, 1, &n) != JNI_OK || n < 1) return nullptr;
    return vm;
}
inline std::string LU_DetectBtDevice() {
    JavaVM* vm = LU_GetVM();
    if (!vm) return "";
    JNIEnv* env = nullptr; bool attached = false;
    if (vm->GetEnv((void**)&env, JNI_VERSION_1_6) == JNI_EDETACHED) {
        if (vm->AttachCurrentThread(&env, nullptr) != JNI_OK) return "";
        attached = true;
    }
    std::string result;
    do {
        jclass at = env->FindClass("android/app/ActivityThread");
        if (!at) break;
        jmethodID cur = env->GetStaticMethodID(at, "currentApplication", "()Landroid/app/Application;");
        if (!cur) break;
        jobject app = env->CallStaticObjectMethod(at, cur);
        if (!app || env->ExceptionCheck()) break;
        jclass ctx = env->FindClass("android/content/Context");
        if (!ctx) break;
        jmethodID gss = env->GetMethodID(ctx, "getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;");
        if (!gss) break;
        jstring audio = env->NewStringUTF("audio");
        jobject am = env->CallObjectMethod(app, gss, audio);
        if (!am || env->ExceptionCheck()) break;
        jclass amc = env->FindClass("android/media/AudioManager");
        if (!amc) break;
        jmethodID gd = env->GetMethodID(amc, "getDevices", "(I)[Landroid/media/AudioDeviceInfo;");
        if (!gd) break;
        auto arr = (jobjectArray)env->CallObjectMethod(am, gd, 2);
        if (!arr || env->ExceptionCheck()) break;
        jclass adi = env->FindClass("android/media/AudioDeviceInfo");
        if (!adi) break;
        jmethodID gt = env->GetMethodID(adi, "getType", "()I");
        jmethodID gp = env->GetMethodID(adi, "getProductName", "()Ljava/lang/CharSequence;");
        jclass cs = env->FindClass("java/lang/CharSequence");
        if (!gt || !gp || !cs) break;
        jmethodID ts = env->GetMethodID(cs, "toString", "()Ljava/lang/String;");
        if (!ts) break;
        int bestPriority = 100;
        jsize n = env->GetArrayLength(arr);
        for (jsize i = 0; i < n; i++) {
            jobject dev = env->GetObjectArrayElement(arr, i);
            if (!dev) continue;
            jint type = env->CallIntMethod(dev, gt);
            int priority = type == 8 ? 0 : (type == 26 || type == 27 || type == 30) ? 1 : type == 23 ? 2 : type == 7 ? 3 : 100;
            if (priority < bestPriority && !env->ExceptionCheck()) {
                jobject name = env->CallObjectMethod(dev, gp);
                if (name && !env->ExceptionCheck()) {
                    auto js = (jstring)env->CallObjectMethod(name, ts);
                    if (js && !env->ExceptionCheck()) {
                        const char* u = env->GetStringUTFChars(js, nullptr);
                        if (u) {
                            std::string candidate(u);
                            env->ReleaseStringUTFChars(js, u);
                            if (!candidate.empty()) { result = candidate; bestPriority = priority; }
                        }
                    }
                }
            }
            env->DeleteLocalRef(dev);
            if (env->ExceptionCheck()) break;
        }
    } while (false);
    if (env->ExceptionCheck()) env->ExceptionClear();
    if (attached) vm->DetachCurrentThread();
    return result;
}
