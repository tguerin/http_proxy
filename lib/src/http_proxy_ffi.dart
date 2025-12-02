import 'dart:async';
import 'dart:ffi';
import 'dart:io';

import 'package:ffi/ffi.dart';

// FFI function typedefs for proxy detection
typedef GetProxyHostNative = Pointer<Utf8> Function();
typedef GetProxyHostDart = Pointer<Utf8> Function();

typedef GetProxyPortNative = Pointer<Utf8> Function();
typedef GetProxyPortDart = Pointer<Utf8> Function();

typedef FreeProxyStringNative = Void Function(Pointer<Utf8>);
typedef FreeProxyStringDart = void Function(Pointer<Utf8>);

// FFI function typedefs for proxy change notifications
typedef ProxyChangedCallbackNative = Void Function();
typedef RegisterCallbackNative = Int32 Function(Pointer<NativeFunction<ProxyChangedCallbackNative>>);
typedef RegisterCallbackDart = int Function(Pointer<NativeFunction<ProxyChangedCallbackNative>>);

typedef StartListenerNative = Int32 Function();
typedef StartListenerDart = int Function();

typedef StopListenerNative = Void Function();
typedef StopListenerDart = void Function();

/// FFI bindings for native proxy detection and change notifications.
class HttpProxyFfi {
  static HttpProxyFfi? _instance;
  static HttpProxyFfi get instance => _instance ??= HttpProxyFfi._();

  late final DynamicLibrary _lib;
  late final GetProxyHostDart _getProxyHost;
  late final GetProxyPortDart _getProxyPort;
  late final FreeProxyStringDart _freeProxyString;
  late final RegisterCallbackDart _registerCallback;
  late final StartListenerDart _startListener;
  late final StopListenerDart _stopListener;

  // Stream controller for proxy change events
  StreamController<void>? _proxyChangedController;
  NativeCallable<ProxyChangedCallbackNative>? _nativeCallback;

  HttpProxyFfi._() {
    _lib = _loadLibrary();
    _getProxyHost = _lib.lookup<NativeFunction<GetProxyHostNative>>('get_proxy_host').asFunction();
    _getProxyPort = _lib.lookup<NativeFunction<GetProxyPortNative>>('get_proxy_port').asFunction();
    _freeProxyString = _lib.lookup<NativeFunction<FreeProxyStringNative>>('free_proxy_string').asFunction();
    _registerCallback =
        _lib.lookup<NativeFunction<RegisterCallbackNative>>('register_proxy_changed_callback').asFunction();
    _startListener = _lib.lookup<NativeFunction<StartListenerNative>>('start_proxy_listener').asFunction();
    _stopListener = _lib.lookup<NativeFunction<StopListenerNative>>('stop_proxy_listener').asFunction();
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

  /// Called from native code when proxy settings change.
  void _onProxyChanged() {
    _proxyChangedController?.add(null);
  }

  /// Stream that emits events when system proxy settings change.
  ///
  /// The stream is broadcast, allowing multiple listeners.
  /// Listening to this stream automatically starts the native listener.
  /// When all listeners cancel, the native listener is stopped.
  ///
  /// Note: On Android, additional setup may be required to receive
  /// proxy change notifications.
  Stream<void> get onProxyChanged {
    _proxyChangedController ??= StreamController<void>.broadcast(
      onListen: _startProxyListener,
      onCancel: _stopProxyListener,
    );
    return _proxyChangedController!.stream;
  }

  void _startProxyListener() {
    if (_nativeCallback != null) {
      return; // Already listening
    }

    // Create a native callable that invokes _onProxyChanged
    _nativeCallback = NativeCallable<ProxyChangedCallbackNative>.listener(_onProxyChanged);

    // Register the callback with native code
    final result = _registerCallback(_nativeCallback!.nativeFunction);
    if (result == 0) {
      _nativeCallback?.close();
      _nativeCallback = null;
      return;
    }

    // Start the native listener
    final startResult = _startListener();
    if (startResult == 0) {
      _registerCallback(nullptr);
      _nativeCallback?.close();
      _nativeCallback = null;
    }
  }

  void _stopProxyListener() {
    if (_nativeCallback == null) {
      return;
    }

    // Stop the native listener
    _stopListener();

    // Unregister the callback
    _registerCallback(nullptr);

    // Close the native callable
    _nativeCallback?.close();
    _nativeCallback = null;
  }

  /// Dispose of resources.
  /// Call this when the plugin is no longer needed.
  void dispose() {
    _stopProxyListener();
    _proxyChangedController?.close();
    _proxyChangedController = null;
  }
}
