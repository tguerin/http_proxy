#
# To learn more about a Podspec see http://guides.cocoapods.org/syntax/podspec.html.
# Run `pod lib lint http_proxy.podspec' to validate before publishing.
#
Pod::Spec.new do |s|
  s.name             = 'http_proxy'
  s.version          = '0.0.1'
  s.summary          = 'A Flutter plugin to get system HTTP proxy settings.'
  s.description      = <<-DESC
A Flutter plugin that retrieves system HTTP proxy settings using native APIs.
                       DESC
  s.homepage         = 'https://github.com/wslaimin/http_proxy'
  s.license          = { :file => '../LICENSE' }
  s.author           = { 'Your Company' => 'email@example.com' }
  s.source           = { :path => '.' }
  
  # Include the shared C source files (same as iOS)
  s.source_files = '../src/proxy_apple.c', '../src/http_proxy.h'
  s.public_header_files = '../src/http_proxy.h'
  
  s.dependency 'FlutterMacOS'
  s.platform = :osx, '10.14'
  
  # Link against required frameworks
  s.frameworks = 'CFNetwork', 'CoreFoundation', 'SystemConfiguration'

  s.pod_target_xcconfig = {
    'DEFINES_MODULE' => 'YES',
    'GCC_PREPROCESSOR_DEFINITIONS' => '$(inherited)',
    'CLANG_ALLOW_NON_MODULAR_INCLUDES_IN_FRAMEWORK_MODULES' => 'YES'
  }
  
  s.swift_version = '5.0'
end

