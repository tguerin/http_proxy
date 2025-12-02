#ifndef HTTP_PROXY_H
#define HTTP_PROXY_H

#include <stdint.h>

#if defined(_WIN32)
#define FFI_EXPORT __declspec(dllexport)
#else
#define FFI_EXPORT __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

/// Callback function type for proxy change notifications.
/// Called when system proxy settings change.
typedef void (*ProxyChangedCallback)(void);

/// Returns the system HTTP proxy host, or NULL if no proxy is configured.
/// The caller must free the returned string using free_proxy_string().
FFI_EXPORT const char* get_proxy_host(void);

/// Returns the system HTTP proxy port as a string, or NULL if no proxy is configured.
/// The caller must free the returned string using free_proxy_string().
FFI_EXPORT const char* get_proxy_port(void);

/// Frees a string returned by get_proxy_host() or get_proxy_port().
FFI_EXPORT void free_proxy_string(const char* str);

/// Registers a callback to be invoked when proxy settings change.
/// Only one callback can be registered at a time.
/// Pass NULL to unregister the current callback.
/// Returns 1 on success, 0 on failure.
FFI_EXPORT int register_proxy_changed_callback(ProxyChangedCallback callback);

/// Starts listening for proxy changes.
/// Must be called after registering a callback.
/// Returns 1 on success, 0 on failure.
FFI_EXPORT int start_proxy_listener(void);

/// Stops listening for proxy changes.
FFI_EXPORT void stop_proxy_listener(void);

#ifdef __cplusplus
}
#endif

#endif // HTTP_PROXY_H
