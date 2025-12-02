import 'http_proxy_ffi.dart';

/// Native implementation wrapper for conditional imports.
class HttpProxyImpl {
  static HttpProxyImpl? _instance;
  static HttpProxyImpl get instance => _instance ??= HttpProxyImpl._();

  HttpProxyImpl._();

  String? getProxyHost() {
    return HttpProxyFfi.instance.getProxyHost();
  }

  String? getProxyPort() {
    return HttpProxyFfi.instance.getProxyPort();
  }
}

HttpProxyImpl createHttpProxyImpl() => HttpProxyImpl.instance;
