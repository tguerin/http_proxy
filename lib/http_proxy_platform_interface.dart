import 'dart:async';

import 'package:plugin_platform_interface/plugin_platform_interface.dart';

import 'src/http_proxy_stub.dart'
    if (dart.library.ffi) 'src/http_proxy_native.dart'
    if (dart.library.js_interop) 'src/http_proxy_web.dart';

abstract class HttpProxyPlatform extends PlatformInterface {
  /// Constructs a HttpProxyPlatform.
  HttpProxyPlatform() : super(token: _token);

  static final Object _token = Object();

  static HttpProxyPlatform _instance = HttpProxyPlatformImpl();

  /// The default instance of [HttpProxyPlatform] to use.
  static HttpProxyPlatform get instance => _instance;

  /// Platform-specific implementations should set this with their own
  /// platform-specific class that extends [HttpProxyPlatform] when
  /// they register themselves.
  static set instance(HttpProxyPlatform instance) {
    PlatformInterface.verifyToken(instance, _token);
    _instance = instance;
  }

  Future<String?> getProxyHost() async {
    throw UnimplementedError('getProxyHost() has not been implemented.');
  }

  Future<String?> getProxyPort() async {
    throw UnimplementedError('getProxyPort() has not been implemented.');
  }

  /// Stream that emits when system proxy settings change.
  Stream<void> get onProxyChanged {
    throw UnimplementedError('onProxyChanged has not been implemented.');
  }

  /// Dispose of resources used by the platform implementation.
  void dispose() {
    throw UnimplementedError('dispose() has not been implemented.');
  }
}

/// Implementation of [HttpProxyPlatform] using conditional imports
/// to select between FFI (native) and web implementations.
class HttpProxyPlatformImpl extends HttpProxyPlatform {
  final HttpProxyImpl _impl = createHttpProxyImpl();

  @override
  Future<String?> getProxyHost() async {
    return _impl.getProxyHost();
  }

  @override
  Future<String?> getProxyPort() async {
    return _impl.getProxyPort();
  }

  @override
  Stream<void> get onProxyChanged => _impl.onProxyChanged;

  @override
  void dispose() {
    _impl.dispose();
  }
}
