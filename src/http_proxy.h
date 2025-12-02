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

/// Returns the system HTTP proxy host, or NULL if no proxy is configured.
/// The caller must free the returned string using free_proxy_string().
FFI_EXPORT const char* get_proxy_host(void);

/// Returns the system HTTP proxy port as a string, or NULL if no proxy is configured.
/// The caller must free the returned string using free_proxy_string().
FFI_EXPORT const char* get_proxy_port(void);

/// Frees a string returned by get_proxy_host() or get_proxy_port().
FFI_EXPORT void free_proxy_string(const char* str);

#ifdef __cplusplus
}
#endif

#endif // HTTP_PROXY_H

