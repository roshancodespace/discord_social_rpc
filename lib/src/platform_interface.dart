import 'package:flutter/services.dart';
import 'package:plugin_platform_interface/plugin_platform_interface.dart';

import 'discord_activity.dart';
import 'discord_auth.dart';
import 'discord_rpc_capability.dart';

abstract class DiscordSocialRpcPlatform extends PlatformInterface {
  DiscordSocialRpcPlatform() : super(token: _token);

  static final Object _token = Object();
  static DiscordSocialRpcPlatform _instance = MethodChannelDiscordSocialRpc();

  static DiscordSocialRpcPlatform get instance => _instance;

  static set instance(DiscordSocialRpcPlatform instance) {
    PlatformInterface.verifyToken(instance, _token);
    _instance = instance;
  }

  Future<bool> isDiscordAppInstalled();
  Future<DiscordRpcCapability> getRpcCapability();
  Future<bool> isNativeReady();
  Future<bool> isBundled();
  Future<bool> loadRuntime(String directoryPath);
  Future<bool> initialize(String applicationId);
  Future<bool> updateActivity(DiscordActivity activity);
  Future<void> clearActivity();
  Future<void> dispose();

  Future<String> getDefaultPresenceScopes();
  Future<DiscordAuthorizationResult> authorize({
    required String applicationId,
    String? scopes,
    String? customSchemeParam,
  });
  Future<DiscordTokenBundle> exchangeCode({
    required String applicationId,
    required String code,
    required String codeVerifier,
    required String redirectUri,
  });
  Future<DiscordTokenBundle> refreshToken({
    required String applicationId,
    required String refreshToken,
  });
  Future<bool> updateTokenAndConnect({
    required String accessToken,
    int tokenType = 1,
  });
  Future<void> disconnect();
  Future<void> revokeToken({
    required String applicationId,
    required String token,
  });
  Future<DiscordConnectionStatus> getStatus();
  Future<DiscordUserInfo?> getCurrentUser();
  Stream<DiscordConnectionStatus> get statusStream;
}

class MethodChannelDiscordSocialRpc extends DiscordSocialRpcPlatform {
  static const _channel = MethodChannel('com.roshancodespace/discord_social_rpc');
  static const _statusChannel = EventChannel(
    'com.roshancodespace/discord_social_rpc/status',
  );

  Stream<DiscordConnectionStatus>? _statusStream;

  @override
  Future<bool> isDiscordAppInstalled() async =>
      await _channel.invokeMethod<bool>('isDiscordAppInstalled') ?? false;

  @override
  Future<DiscordRpcCapability> getRpcCapability() async {
    final res = await _channel.invokeMapMethod<Object?, Object?>(
      'getRpcCapability',
    );
    if (res == null) return const DiscordRpcCapability();
    return DiscordRpcCapability.fromMap(res);
  }

  @override
  Future<bool> isNativeReady() async =>
      await _channel.invokeMethod<bool>('isNativeReady') ?? false;

  @override
  Future<bool> isBundled() async =>
      await _channel.invokeMethod<bool>('isBundled') ?? false;

  @override
  Future<bool> loadRuntime(String directoryPath) async =>
      await _channel.invokeMethod<bool>('loadRuntime', {
        'directoryPath': directoryPath,
      }) ??
      false;

  @override
  Future<bool> initialize(String applicationId) async =>
      await _channel.invokeMethod<bool>('initialize', {
        'applicationId': applicationId,
      }) ??
      false;

  @override
  Future<bool> updateActivity(DiscordActivity activity) async =>
      await _channel.invokeMethod<bool>('updateActivity', activity.toMap()) ??
      false;

  @override
  Future<void> clearActivity() => _channel.invokeMethod<void>('clearActivity');

  @override
  Future<void> dispose() => _channel.invokeMethod<void>('dispose');

  @override
  Future<String> getDefaultPresenceScopes() async =>
      await _channel.invokeMethod<String>('getDefaultPresenceScopes') ??
      'openid sdk.social_layer_presence';

  @override
  Future<DiscordAuthorizationResult> authorize({
    required String applicationId,
    String? scopes,
    String? customSchemeParam,
  }) async {
    final res = await _channel.invokeMapMethod<Object?, Object?>('authorize', {
      'applicationId': applicationId,
      if (scopes != null && scopes.isNotEmpty) 'scopes': scopes,
      if (customSchemeParam != null && customSchemeParam.isNotEmpty)
        'customSchemeParam': customSchemeParam,
    });
    if (res == null) {
      throw PlatformException(code: 'AUTH_FAILED', message: 'Empty response');
    }
    return DiscordAuthorizationResult.fromMap(res);
  }

  @override
  Future<DiscordTokenBundle> exchangeCode({
    required String applicationId,
    required String code,
    required String codeVerifier,
    required String redirectUri,
  }) async {
    final res = await _channel.invokeMapMethod<Object?, Object?>(
      'exchangeCode',
      {
        'applicationId': applicationId,
        'code': code,
        'codeVerifier': codeVerifier,
        'redirectUri': redirectUri,
      },
    );
    if (res == null) {
      throw PlatformException(code: 'TOKEN_FAILED', message: 'Empty response');
    }
    return DiscordTokenBundle.fromMap(res);
  }

  @override
  Future<DiscordTokenBundle> refreshToken({
    required String applicationId,
    required String refreshToken,
  }) async {
    final res = await _channel.invokeMapMethod<Object?, Object?>(
      'refreshToken',
      {'applicationId': applicationId, 'refreshToken': refreshToken},
    );
    if (res == null) {
      throw PlatformException(
        code: 'REFRESH_FAILED',
        message: 'Empty response',
      );
    }
    return DiscordTokenBundle.fromMap(res);
  }

  @override
  Future<bool> updateTokenAndConnect({
    required String accessToken,
    int tokenType = 1,
  }) async =>
      await _channel.invokeMethod<bool>('updateTokenAndConnect', {
        'accessToken': accessToken,
        'tokenType': tokenType,
      }) ??
      false;

  @override
  Future<void> disconnect() => _channel.invokeMethod<void>('disconnect');

  @override
  Future<void> revokeToken({
    required String applicationId,
    required String token,
  }) => _channel.invokeMethod<void>('revokeToken', {
    'applicationId': applicationId,
    'token': token,
  });

  @override
  Future<DiscordConnectionStatus> getStatus() async {
    final raw = await _channel.invokeMethod<int>('getStatus');
    return DiscordConnectionStatus.fromValue(raw);
  }

  @override
  Future<DiscordUserInfo?> getCurrentUser() async {
    final res = await _channel.invokeMapMethod<Object?, Object?>(
      'getCurrentUser',
    );
    if (res == null) return null;
    return DiscordUserInfo.fromMap(res);
  }

  @override
  Stream<DiscordConnectionStatus> get statusStream =>
      _statusStream ??= _statusChannel.receiveBroadcastStream().map(
        (event) => DiscordConnectionStatus.fromValue(event as int?),
      );
}
