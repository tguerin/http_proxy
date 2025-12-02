#include "http_proxy.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <pthread.h>
#include <CoreFoundation/CoreFoundation.h>
#include <CFNetwork/CFNetwork.h>
#include <SystemConfiguration/SystemConfiguration.h>

// Global state for proxy change notifications
static ProxyChangedCallback g_callback = NULL;
static SCDynamicStoreRef g_dynamic_store = NULL;
static CFRunLoopSourceRef g_run_loop_source = NULL;
static CFRunLoopRef g_run_loop = NULL;
static pthread_t g_listener_thread;
static volatile int g_listener_running = 0;

// Helper function to convert CFString to C string (caller must free)
static char* cf_string_to_c_string(CFStringRef cf_str) {
    if (cf_str == NULL) {
        return NULL;
    }
    
    CFIndex length = CFStringGetLength(cf_str);
    CFIndex max_size = CFStringGetMaximumSizeForEncoding(length, kCFStringEncodingUTF8) + 1;
    char* buffer = (char*)malloc(max_size);
    
    if (buffer == NULL) {
        return NULL;
    }
    
    if (!CFStringGetCString(cf_str, buffer, max_size, kCFStringEncodingUTF8)) {
        free(buffer);
        return NULL;
    }
    
    return buffer;
}

FFI_EXPORT const char* get_proxy_host(void) {
    CFDictionaryRef proxy_settings = CFNetworkCopySystemProxySettings();
    if (proxy_settings == NULL) {
        return NULL;
    }
    
    // Check if HTTP proxy is enabled
    CFNumberRef http_enable = (CFNumberRef)CFDictionaryGetValue(proxy_settings, kCFNetworkProxiesHTTPEnable);
    if (http_enable == NULL) {
        CFRelease(proxy_settings);
        return NULL;
    }
    
    int enabled = 0;
    if (!CFNumberGetValue(http_enable, kCFNumberIntType, &enabled) || !enabled) {
        CFRelease(proxy_settings);
        return NULL;
    }
    
    // Get the proxy host
    CFStringRef proxy_host = (CFStringRef)CFDictionaryGetValue(proxy_settings, kCFNetworkProxiesHTTPProxy);
    char* result = cf_string_to_c_string(proxy_host);
    
    CFRelease(proxy_settings);
    return result;
}

FFI_EXPORT const char* get_proxy_port(void) {
    CFDictionaryRef proxy_settings = CFNetworkCopySystemProxySettings();
    if (proxy_settings == NULL) {
        return NULL;
    }
    
    // Check if HTTP proxy is enabled
    CFNumberRef http_enable = (CFNumberRef)CFDictionaryGetValue(proxy_settings, kCFNetworkProxiesHTTPEnable);
    if (http_enable == NULL) {
        CFRelease(proxy_settings);
        return NULL;
    }
    
    int enabled = 0;
    if (!CFNumberGetValue(http_enable, kCFNumberIntType, &enabled) || !enabled) {
        CFRelease(proxy_settings);
        return NULL;
    }
    
    // Get the proxy port
    CFNumberRef proxy_port_num = (CFNumberRef)CFDictionaryGetValue(proxy_settings, kCFNetworkProxiesHTTPPort);
    if (proxy_port_num == NULL) {
        CFRelease(proxy_settings);
        return NULL;
    }
    
    long port = 0;
    if (!CFNumberGetValue(proxy_port_num, kCFNumberLongType, &port)) {
        CFRelease(proxy_settings);
        return NULL;
    }
    
    // Convert port number to string
    char* result = (char*)malloc(16);
    if (result != NULL) {
        snprintf(result, 16, "%ld", port);
    }
    
    CFRelease(proxy_settings);
    return result;
}

FFI_EXPORT void free_proxy_string(const char* str) {
    if (str != NULL) {
        free((void*)str);
    }
}

// SCDynamicStore callback - called when proxy settings change
static void dynamic_store_callback(SCDynamicStoreRef store, CFArrayRef changedKeys, void *info) {
    (void)store;
    (void)changedKeys;
    (void)info;
    
    if (g_callback != NULL) {
        g_callback();
    }
}

// Background thread function for running the CFRunLoop
static void* listener_thread_func(void* arg) {
    (void)arg;
    
    g_run_loop = CFRunLoopGetCurrent();
    CFRunLoopAddSource(g_run_loop, g_run_loop_source, kCFRunLoopDefaultMode);
    
    while (g_listener_running) {
        CFRunLoopRunInMode(kCFRunLoopDefaultMode, 1.0, true);
    }
    
    CFRunLoopRemoveSource(g_run_loop, g_run_loop_source, kCFRunLoopDefaultMode);
    g_run_loop = NULL;
    
    return NULL;
}

FFI_EXPORT int register_proxy_changed_callback(ProxyChangedCallback callback) {
    g_callback = callback;
    return 1;
}

FFI_EXPORT int start_proxy_listener(void) {
    if (g_listener_running) {
        return 1; // Already running
    }
    
    if (g_callback == NULL) {
        return 0; // No callback registered
    }
    
    // Create SCDynamicStore context
    SCDynamicStoreContext context = {0, NULL, NULL, NULL, NULL};
    
    // Create the dynamic store
    g_dynamic_store = SCDynamicStoreCreate(
        kCFAllocatorDefault,
        CFSTR("HttpProxyPlugin"),
        dynamic_store_callback,
        &context
    );
    
    if (g_dynamic_store == NULL) {
        return 0;
    }
    
    // Set up notification keys for proxy settings
    // Watch for changes to proxy configuration
    CFStringRef proxyKey = SCDynamicStoreKeyCreateProxies(kCFAllocatorDefault);
    CFArrayRef keys = CFArrayCreate(
        kCFAllocatorDefault,
        (const void**)&proxyKey,
        1,
        &kCFTypeArrayCallBacks
    );
    
    if (!SCDynamicStoreSetNotificationKeys(g_dynamic_store, keys, NULL)) {
        CFRelease(keys);
        CFRelease(proxyKey);
        CFRelease(g_dynamic_store);
        g_dynamic_store = NULL;
        return 0;
    }
    
    CFRelease(keys);
    CFRelease(proxyKey);
    
    // Create run loop source
    g_run_loop_source = SCDynamicStoreCreateRunLoopSource(
        kCFAllocatorDefault,
        g_dynamic_store,
        0
    );
    
    if (g_run_loop_source == NULL) {
        CFRelease(g_dynamic_store);
        g_dynamic_store = NULL;
        return 0;
    }
    
    // Start listener thread
    g_listener_running = 1;
    if (pthread_create(&g_listener_thread, NULL, listener_thread_func, NULL) != 0) {
        CFRelease(g_run_loop_source);
        CFRelease(g_dynamic_store);
        g_run_loop_source = NULL;
        g_dynamic_store = NULL;
        g_listener_running = 0;
        return 0;
    }
    
    return 1;
}

FFI_EXPORT void stop_proxy_listener(void) {
    if (!g_listener_running) {
        return;
    }
    
    g_listener_running = 0;
    
    // Wake up the run loop so it can exit
    if (g_run_loop != NULL) {
        CFRunLoopStop(g_run_loop);
    }
    
    // Wait for thread to finish
    pthread_join(g_listener_thread, NULL);
    
    // Clean up
    if (g_run_loop_source != NULL) {
        CFRelease(g_run_loop_source);
        g_run_loop_source = NULL;
    }
    
    if (g_dynamic_store != NULL) {
        CFRelease(g_dynamic_store);
        g_dynamic_store = NULL;
    }
}
