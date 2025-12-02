/// Web implementation of HTTP proxy detection.
///
/// Browsers handle proxy settings at the system/browser level,
/// and JavaScript does not have access to proxy configuration.
/// This stub implementation always returns null.
class HttpProxyImpl {
  static HttpProxyImpl? _instance;
  static HttpProxyImpl get instance => _instance ??= HttpProxyImpl._();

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
}

HttpProxyImpl createHttpProxyImpl() => HttpProxyImpl.instance;
