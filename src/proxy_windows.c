#include "http_proxy.h"
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <winhttp.h>

#pragma comment(lib, "winhttp.lib")

// Global state for proxy change notifications
static ProxyChangedCallback g_callback = NULL;
static HANDLE g_listener_thread = NULL;
static HANDLE g_stop_event = NULL;
static volatile int g_listener_running = 0;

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

// Registry key path for Internet Settings (where proxy is stored)
static const wchar_t* INTERNET_SETTINGS_KEY = 
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings";

// Background thread function for monitoring registry changes
static DWORD WINAPI listener_thread_func(LPVOID arg) {
    (void)arg;
    
    HKEY hKey;
    LONG result = RegOpenKeyExW(
        HKEY_CURRENT_USER,
        INTERNET_SETTINGS_KEY,
        0,
        KEY_NOTIFY,
        &hKey
    );
    
    if (result != ERROR_SUCCESS) {
        return 1;
    }
    
    HANDLE change_event = CreateEvent(NULL, FALSE, FALSE, NULL);
    if (change_event == NULL) {
        RegCloseKey(hKey);
        return 1;
    }
    
    HANDLE wait_handles[2] = { change_event, g_stop_event };
    
    while (g_listener_running) {
        // Register for notification on the next change
        result = RegNotifyChangeKeyValue(
            hKey,
            FALSE,  // Don't watch subtree
            REG_NOTIFY_CHANGE_LAST_SET,  // Notify on value changes
            change_event,
            TRUE    // Asynchronous
        );
        
        if (result != ERROR_SUCCESS) {
            break;
        }
        
        // Wait for either a change or stop signal
        DWORD wait_result = WaitForMultipleObjects(2, wait_handles, FALSE, INFINITE);
        
        if (wait_result == WAIT_OBJECT_0) {
            // Registry changed - invoke callback
            if (g_callback != NULL && g_listener_running) {
                g_callback();
            }
        } else if (wait_result == WAIT_OBJECT_0 + 1) {
            // Stop event signaled
            break;
        } else {
            // Error
            break;
        }
    }
    
    CloseHandle(change_event);
    RegCloseKey(hKey);
    
    return 0;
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
    
    // Create stop event
    g_stop_event = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (g_stop_event == NULL) {
        return 0;
    }
    
    // Start listener thread
    g_listener_running = 1;
    g_listener_thread = CreateThread(
        NULL,
        0,
        listener_thread_func,
        NULL,
        0,
        NULL
    );
    
    if (g_listener_thread == NULL) {
        CloseHandle(g_stop_event);
        g_stop_event = NULL;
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
    
    // Signal stop event
    if (g_stop_event != NULL) {
        SetEvent(g_stop_event);
    }
    
    // Wait for thread to finish
    if (g_listener_thread != NULL) {
        WaitForSingleObject(g_listener_thread, 5000);
        CloseHandle(g_listener_thread);
        g_listener_thread = NULL;
    }
    
    // Clean up
    if (g_stop_event != NULL) {
        CloseHandle(g_stop_event);
        g_stop_event = NULL;
    }
}
