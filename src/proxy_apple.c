#include "http_proxy.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <CoreFoundation/CoreFoundation.h>
#include <CFNetwork/CFNetwork.h>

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

