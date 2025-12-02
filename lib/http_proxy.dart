import 'dart:async';
import 'dart:io';

import 'package:flutter_user_certificates_android/flutter_user_certificates_android.dart';
import 'package:http_proxy/http_proxy_platform_interface.dart' show HttpProxyPlatform;

class HttpProxy extends HttpOverrides {
  String? host;
  String? port;
  Map<String, DERCertificate>? certs = {};

  HttpProxy._(this.host, this.port, {this.certs});

  /// Creates an [HttpProxy] instance with the current system proxy settings.
  ///
  /// On Android, this also loads user-installed certificates.
  static Future<HttpProxy> createHttpProxy() async {
    Map<String, DERCertificate>? certs;
    if (Platform.isAndroid) {
      certs = await FlutterUserCertificatesAndroid().getUserCertificates();
    }

    return HttpProxy._(
      await HttpProxyPlatform.instance.getProxyHost(),
      await HttpProxyPlatform.instance.getProxyPort(),
      certs: certs,
    );
  }

  /// Stream that emits when system proxy settings change.
  ///
  /// Use this to automatically update your proxy configuration when the
  /// user changes their system proxy settings.
  ///
  /// Example:
  /// ```dart
  /// HttpProxy.onProxyChanged.listen((_) async {
  ///   final proxy = await HttpProxy.createHttpProxy();
  ///   HttpOverrides.global = proxy;
  /// });
  /// ```
  ///
  /// Supported platforms:
  /// - macOS: Uses SCDynamicStore notifications
  /// - iOS: Uses SCDynamicStore notifications
  /// - Windows: Uses registry change notifications
  /// - Android: Uses PROXY_CHANGE_ACTION broadcast
  /// - Web: Never emits (browsers don't expose proxy settings)
  static Stream<void> get onProxyChanged => HttpProxyPlatform.instance.onProxyChanged;

  /// Disposes of resources used for proxy change notifications.
  ///
  /// Call this when you no longer need to listen for proxy changes.
  static void dispose() {
    HttpProxyPlatform.instance.dispose();
  }

  @override
  HttpClient createHttpClient(SecurityContext? passedContext) {
    var context = passedContext;

    if (Platform.isAndroid) {
      if (certs != null) {
        context ??= SecurityContext.defaultContext;
        for (DERCertificate cert in certs!.values) {
          context.setTrustedCertificatesBytes(cert.toPEM().bytes);
        }
      }
    }

    return super.createHttpClient(context);
  }

  @override
  String findProxyFromEnvironment(Uri url, Map<String, String>? environment) {
    if (host == null) {
      return super.findProxyFromEnvironment(url, environment);
    }

    if (environment == null) {
      environment = {};
    }

    if (port != null) {
      environment['http_proxy'] = '$host:$port';
      environment['https_proxy'] = '$host:$port';
    }

    return super.findProxyFromEnvironment(url, environment);
  }
}
