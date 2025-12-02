import 'dart:ffi';
import 'dart:io';

import 'package:ffi/ffi.dart';

// FFI function typedefs
typedef GetProxyHostNative = Pointer<Utf8> Function();
typedef GetProxyHostDart = Pointer<Utf8> Function();

typedef GetProxyPortNative = Pointer<Utf8> Function();
typedef GetProxyPortDart = Pointer<Utf8> Function();

typedef FreeProxyStringNative = Void Function(Pointer<Utf8>);
typedef FreeProxyStringDart = void Function(Pointer<Utf8>);

/// FFI bindings for native proxy detection.
class HttpProxyFfi {
  static HttpProxyFfi? _instance;
  static HttpProxyFfi get instance => _instance ??= HttpProxyFfi._();

  late final DynamicLibrary _lib;
  late final GetProxyHostDart _getProxyHost;
  late final GetProxyPortDart _getProxyPort;
  late final FreeProxyStringDart _freeProxyString;

  HttpProxyFfi._() {
    _lib = _loadLibrary();
    _getProxyHost = _lib.lookup<NativeFunction<GetProxyHostNative>>('get_proxy_host').asFunction();
    _getProxyPort = _lib.lookup<NativeFunction<GetProxyPortNative>>('get_proxy_port').asFunction();
    _freeProxyString = _lib.lookup<NativeFunction<FreeProxyStringNative>>('free_proxy_string').asFunction();
  }

  static DynamicLibrary _loadLibrary() {
    if (Platform.isAndroid) {
      return DynamicLibrary.open('libhttp_proxy.so');
    } else if (Platform.isIOS) {
      return DynamicLibrary.process();
    } else if (Platform.isMacOS) {
      return DynamicLibrary.process();
    } else if (Platform.isWindows) {
      return DynamicLibrary.open('http_proxy_plugin.dll');
    } else if (Platform.isLinux) {
      return DynamicLibrary.open('libhttp_proxy_plugin.so');
    } else {
      throw UnsupportedError('Platform ${Platform.operatingSystem} is not supported');
    }
  }

  /// Gets the system HTTP proxy host.
  /// Returns null if no proxy is configured.
  String? getProxyHost() {
    final ptr = _getProxyHost();
    if (ptr == nullptr) {
      return null;
    }
    final result = ptr.toDartString();
    _freeProxyString(ptr);
    return result;
  }

  /// Gets the system HTTP proxy port.
  /// Returns null if no proxy is configured.
  String? getProxyPort() {
    final ptr = _getProxyPort();
    if (ptr == nullptr) {
      return null;
    }
    final result = ptr.toDartString();
    _freeProxyString(ptr);
    return result;
  }
}
