/// Stub implementation used for conditional imports.
/// This file should never be imported directly.

class HttpProxyImpl {
  static HttpProxyImpl? _instance;
  static HttpProxyImpl get instance => _instance ??= HttpProxyImpl._();

  HttpProxyImpl._();

  String? getProxyHost() {
    throw UnsupportedError('Cannot get proxy host without dart:ffi or web support');
  }

  String? getProxyPort() {
    throw UnsupportedError('Cannot get proxy port without dart:ffi or web support');
  }
}

HttpProxyImpl createHttpProxyImpl() => HttpProxyImpl.instance;
