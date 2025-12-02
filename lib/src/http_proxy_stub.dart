import 'dart:async';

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

  Stream<void> get onProxyChanged {
    throw UnsupportedError('Cannot listen for proxy changes without dart:ffi or web support');
  }

  void dispose() {}
}

HttpProxyImpl createHttpProxyImpl() => HttpProxyImpl.instance;
