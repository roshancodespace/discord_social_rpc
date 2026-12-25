import 'dart:ffi';
import 'dart:io';

import 'package:flutter/foundation.dart';

import 'discord_activity.dart';
import 'discord_auth.dart';
import 'discord_rpc_capability.dart';
import 'platform_interface.dart';
import 'runtime_bundle.dart';

class DiscordSocialRpc {
  final DiscordRuntimeManager? runtime;
  bool _initialized = false;

  DiscordSocialRpc({
    Map<Abi, DiscordRuntimeSpec>? runtimeBundles,
    Future<Directory> Function()? storageDirectoryProvider,
  }) : runtime = runtimeBundles != null
           ? DiscordRuntimeManager(
               bundles: runtimeBundles,
               storageDirectoryProvider: storageDirectoryProvider,
             )
           : null;

  bool get isSupported => !kIsWeb && Platform.isAndroid;
  bool get isInitialized => _initialized;

  DiscordSocialRpcPlatform get _platform => DiscordSocialRpcPlatform.instance;

  Future<bool> isDiscordAppInstalled() async {
    if (!isSupported) return false;
    try {
      return await _platform.isDiscordAppInstalled();
    } catch (_) {
      return false;
    }
  }

  Future<DiscordRpcCapability> getRpcCapability() async {
    if (!isSupported) return const DiscordRpcCapability();
    try {
      return await _platform.getRpcCapability();
    } catch (_) {
      return const DiscordRpcCapability();
    }
  }

  Future<bool> isRpcServiceAvailable() async {
    final capability = await getRpcCapability();
    return capability.isOfficialRpcAvailable;
  }

  Future<bool> isBundled() async {
    if (!isSupported) return false;
    try {
      return await _platform.isBundled();
    } catch (_) {
      return false;
    }
  }

  Future<bool> isNativeReady() async {
    if (!isSupported) return false;
    try {
      return await _platform.isNativeReady();
    } catch (_) {
      return false;
    }
  }

  Future<bool> ensureRuntimeLoaded() async {
    if (!isSupported) return false;
    if (await isNativeReady()) return true;

    final manager = runtime;
    if (manager == null) return false;

    final path = await manager.getInstalledDirectoryPath();
    if (path == null) return false;

    try {
      return await _platform.loadRuntime(path);
    } catch (_) {
      return false;
    }
  }

  Future<bool> initialize(String applicationId) async {
    if (!isSupported) return false;
    final loaded = await ensureRuntimeLoaded();
    if (!loaded) return false;

    try {
      _initialized = await _platform.initialize(applicationId);
      return _initialized;
    } catch (_) {
      _initialized = false;
      return false;
    }
  }

  Future<String> getDefaultPresenceScopes() async {
    if (!isSupported) return 'openid sdk.social_layer_presence';
    return _platform.getDefaultPresenceScopes();
  }

  Future<DiscordAuthorizationResult> authorize({
    required String applicationId,
    String? scopes,
    String? customSchemeParam,
  }) async {
    if (!isSupported) {
      throw UnsupportedError('Supported on Android only');
    }
    if (!_initialized && !await initialize(applicationId)) {
      throw StateError('Discord Social SDK is not ready');
    }
    return _platform.authorize(
      applicationId: applicationId,
      scopes: scopes,
      customSchemeParam: customSchemeParam,
    );
  }

  Future<DiscordTokenBundle> exchangeCode({
    required String applicationId,
    required String code,
    required String codeVerifier,
    required String redirectUri,
  }) async {
    if (!isSupported) {
      throw UnsupportedError('Supported on Android only');
    }
    if (!_initialized && !await initialize(applicationId)) {
      throw StateError('Discord Social SDK is not ready');
    }
    return _platform.exchangeCode(
      applicationId: applicationId,
      code: code,
      codeVerifier: codeVerifier,
      redirectUri: redirectUri,
    );
  }

  Future<DiscordTokenBundle> refreshToken({
    required String applicationId,
    required String refreshToken,
  }) async {
    if (!isSupported) {
      throw UnsupportedError('Supported on Android only');
    }
    if (!_initialized && !await initialize(applicationId)) {
      throw StateError('Discord Social SDK is not ready');
    }
    return _platform.refreshToken(
      applicationId: applicationId,
      refreshToken: refreshToken,
    );
  }

  Future<bool> connectWithToken(
    String accessToken, {
    int tokenType = 1,
  }) async {
    if (!isSupported || !_initialized) return false;
    try {
      return await _platform.updateTokenAndConnect(
        accessToken: accessToken,
        tokenType: tokenType,
      );
    } catch (_) {
      return false;
    }
  }

  Future<DiscordTokenBundle> loginWithOAuth(
    String applicationId, {
    String? scopes,
    String? customSchemeParam,
  }) async {
    final auth = await authorize(
      applicationId: applicationId,
      scopes: scopes,
      customSchemeParam: customSchemeParam,
    );
    final tokens = await exchangeCode(
      applicationId: applicationId,
      code: auth.code,
      codeVerifier: auth.codeVerifier,
      redirectUri: auth.redirectUri,
    );
    await connectWithToken(tokens.accessToken, tokenType: tokens.tokenType);
    return tokens;
  }

  Future<void> disconnect() async {
    if (!isSupported || !_initialized) return;
    try {
      await _platform.disconnect();
    } catch (_) {}
  }

  Future<void> revokeToken({
    required String applicationId,
    required String token,
  }) async {
    if (!isSupported || !_initialized) return;
    try {
      await _platform.revokeToken(applicationId: applicationId, token: token);
    } catch (_) {}
  }

  Future<DiscordConnectionStatus> getStatus() async {
    if (!isSupported || !_initialized) {
      return DiscordConnectionStatus.disconnected;
    }
    try {
      return await _platform.getStatus();
    } catch (_) {
      return DiscordConnectionStatus.disconnected;
    }
  }

  Future<DiscordUserInfo?> getCurrentUser() async {
    if (!isSupported || !_initialized) return null;
    try {
      return await _platform.getCurrentUser();
    } catch (_) {
      return null;
    }
  }

  Stream<DiscordConnectionStatus> get statusStream {
    if (!isSupported) return const Stream.empty();
    return _platform.statusStream;
  }

  Future<bool> updateActivity(DiscordActivity activity) async {
    if (!isSupported || !_initialized) return false;
    try {
      return await _platform.updateActivity(activity);
    } catch (_) {
      return false;
    }
  }

  Future<void> clearActivity() async {
    if (!isSupported || !_initialized) return;
    try {
      await _platform.clearActivity();
    } catch (_) {}
  }

  Future<void> dispose() async {
    if (!isSupported) return;
    _initialized = false;
    try {
      await _platform.dispose();
    } catch (_) {}
  }
}
