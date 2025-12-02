import 'dart:async';

/// Web implementation of HTTP proxy detection.
///
/// Browsers handle proxy settings at the system/browser level,
/// and JavaScript does not have access to proxy configuration.
/// This stub implementation always returns null and never emits
/// proxy change events.
class HttpProxyImpl {
  static HttpProxyImpl? _instance;
  static HttpProxyImpl get instance => _instance ??= HttpProxyImpl._();

  // Never-emitting stream controller for web
  final StreamController<void> _proxyChangedController = StreamController<void>.broadcast();

  HttpProxyImpl._();

  /// Web browsers do not expose proxy settings to JavaScript.
  /// Always returns null.
  String? getProxyHost() {
    return null;
  }

  /// Web browsers do not expose proxy settings to JavaScript.
  /// Always returns null.
  String? getProxyPort() {
    return null;
  }

  /// Stream that never emits on web platform.
  /// Web browsers do not provide proxy change notifications.
  Stream<void> get onProxyChanged => _proxyChangedController.stream;

  void dispose() {
    _proxyChangedController.close();
  }
}

HttpProxyImpl createHttpProxyImpl() => HttpProxyImpl.instance;
