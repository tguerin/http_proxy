#include "http_proxy.h"
#include <stdlib.h>
#include <string.h>
#include <jni.h>
#include <pthread.h>

// Thread-local storage for JNI environment
static JavaVM* g_jvm = NULL;
static pthread_key_t g_env_key;
static pthread_once_t g_key_once = PTHREAD_ONCE_INIT;

static void detach_current_thread(void* value) {
    if (g_jvm != NULL && value != NULL) {
        (*g_jvm)->DetachCurrentThread(g_jvm);
    }
}

static void create_env_key(void) {
    pthread_key_create(&g_env_key, detach_current_thread);
}

// Called when the native library is loaded
JNIEXPORT jint JNI_OnLoad(JavaVM* vm, void* reserved) {
    g_jvm = vm;
    pthread_once(&g_key_once, create_env_key);
    return JNI_VERSION_1_6;
}

// Get JNIEnv for current thread
static JNIEnv* get_jni_env(void) {
    if (g_jvm == NULL) {
        return NULL;
    }
    
    JNIEnv* env = (JNIEnv*)pthread_getspecific(g_env_key);
    if (env != NULL) {
        return env;
    }
    
    jint result = (*g_jvm)->GetEnv(g_jvm, (void**)&env, JNI_VERSION_1_6);
    if (result == JNI_EDETACHED) {
        if ((*g_jvm)->AttachCurrentThread(g_jvm, &env, NULL) != JNI_OK) {
            return NULL;
        }
        pthread_setspecific(g_env_key, env);
    } else if (result != JNI_OK) {
        return NULL;
    }
    
    return env;
}

// Helper function to get system property via JNI
static char* get_system_property(const char* property_name) {
    JNIEnv* env = get_jni_env();
    if (env == NULL) {
        return NULL;
    }
    
    // Find System class
    jclass system_class = (*env)->FindClass(env, "java/lang/System");
    if (system_class == NULL) {
        (*env)->ExceptionClear(env);
        return NULL;
    }
    
    // Get getProperty method
    jmethodID get_property_method = (*env)->GetStaticMethodID(
        env, system_class, "getProperty", "(Ljava/lang/String;)Ljava/lang/String;");
    if (get_property_method == NULL) {
        (*env)->ExceptionClear(env);
        (*env)->DeleteLocalRef(env, system_class);
        return NULL;
    }
    
    // Create Java string for property name
    jstring j_property_name = (*env)->NewStringUTF(env, property_name);
    if (j_property_name == NULL) {
        (*env)->ExceptionClear(env);
        (*env)->DeleteLocalRef(env, system_class);
        return NULL;
    }
    
    // Call System.getProperty()
    jstring j_result = (jstring)(*env)->CallStaticObjectMethod(
        env, system_class, get_property_method, j_property_name);
    
    (*env)->DeleteLocalRef(env, j_property_name);
    (*env)->DeleteLocalRef(env, system_class);
    
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
        return NULL;
    }
    
    if (j_result == NULL) {
        return NULL;
    }
    
    // Convert Java string to C string
    const char* c_result = (*env)->GetStringUTFChars(env, j_result, NULL);
    if (c_result == NULL) {
        (*env)->DeleteLocalRef(env, j_result);
        return NULL;
    }
    
    char* result = strdup(c_result);
    
    (*env)->ReleaseStringUTFChars(env, j_result, c_result);
    (*env)->DeleteLocalRef(env, j_result);
    
    return result;
}

FFI_EXPORT const char* get_proxy_host(void) {
    return get_system_property("http.proxyHost");
}

FFI_EXPORT const char* get_proxy_port(void) {
    return get_system_property("http.proxyPort");
}

FFI_EXPORT void free_proxy_string(const char* str) {
    if (str != NULL) {
        free((void*)str);
    }
}

