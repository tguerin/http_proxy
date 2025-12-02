#include "http_proxy.h"
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <winhttp.h>

#pragma comment(lib, "winhttp.lib")

// Helper function to convert wide string to UTF-8 (caller must free)
static char* wide_to_utf8(const wchar_t* wide_str) {
    if (wide_str == NULL) {
        return NULL;
    }
    
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, wide_str, -1, NULL, 0, NULL, NULL);
    if (size_needed <= 0) {
        return NULL;
    }
    
    char* utf8_str = (char*)malloc(size_needed);
    if (utf8_str == NULL) {
        return NULL;
    }
    
    if (WideCharToMultiByte(CP_UTF8, 0, wide_str, -1, utf8_str, size_needed, NULL, NULL) == 0) {
        free(utf8_str);
        return NULL;
    }
    
    return utf8_str;
}

// Parse proxy string to extract host (format: "host:port" or "http://host:port")
static char* extract_host(const char* proxy_str) {
    if (proxy_str == NULL) {
        return NULL;
    }
    
    const char* start = proxy_str;
    
    // Skip protocol prefix if present
    if (strncmp(start, "http://", 7) == 0) {
        start += 7;
    } else if (strncmp(start, "https://", 8) == 0) {
        start += 8;
    }
    
    // Find the colon separating host and port
    const char* colon = strchr(start, ':');
    if (colon == NULL) {
        // No port, return the whole string as host
        return _strdup(start);
    }
    
    // Extract host part
    size_t host_len = colon - start;
    char* host = (char*)malloc(host_len + 1);
    if (host == NULL) {
        return NULL;
    }
    
    strncpy(host, start, host_len);
    host[host_len] = '\0';
    
    return host;
}

// Parse proxy string to extract port (format: "host:port" or "http://host:port")
static char* extract_port(const char* proxy_str) {
    if (proxy_str == NULL) {
        return NULL;
    }
    
    const char* start = proxy_str;
    
    // Skip protocol prefix if present
    if (strncmp(start, "http://", 7) == 0) {
        start += 7;
    } else if (strncmp(start, "https://", 8) == 0) {
        start += 8;
    }
    
    // Find the colon separating host and port
    const char* colon = strchr(start, ':');
    if (colon == NULL) {
        return NULL;
    }
    
    // Extract port part
    return _strdup(colon + 1);
}

// Get the proxy configuration from Windows
static char* get_proxy_string(void) {
    WINHTTP_CURRENT_USER_IE_PROXY_CONFIG proxy_config;
    memset(&proxy_config, 0, sizeof(proxy_config));
    
    if (!WinHttpGetIEProxyConfigForCurrentUser(&proxy_config)) {
        return NULL;
    }
    
    char* result = NULL;
    
    if (proxy_config.lpszProxy != NULL) {
        result = wide_to_utf8(proxy_config.lpszProxy);
        GlobalFree(proxy_config.lpszProxy);
    }
    
    if (proxy_config.lpszProxyBypass != NULL) {
        GlobalFree(proxy_config.lpszProxyBypass);
    }
    
    if (proxy_config.lpszAutoConfigUrl != NULL) {
        GlobalFree(proxy_config.lpszAutoConfigUrl);
    }
    
    return result;
}

FFI_EXPORT const char* get_proxy_host(void) {
    char* proxy_str = get_proxy_string();
    if (proxy_str == NULL) {
        return NULL;
    }
    
    char* host = extract_host(proxy_str);
    free(proxy_str);
    
    return host;
}

FFI_EXPORT const char* get_proxy_port(void) {
    char* proxy_str = get_proxy_string();
    if (proxy_str == NULL) {
        return NULL;
    }
    
    char* port = extract_port(proxy_str);
    free(proxy_str);
    
    return port;
}

FFI_EXPORT void free_proxy_string(const char* str) {
    if (str != NULL) {
        free((void*)str);
    }
}

