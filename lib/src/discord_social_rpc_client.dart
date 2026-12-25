import 'dart:ffi';
import 'dart:io';

import 'package:flutter/foundation.dart';

import 'discord_activity.dart';
import 'platform_interface.dart';
import 'runtime_bundle.dart';

/// Client for unauthenticated Discord Rich Presence on Android.
///
/// Requires the Discord Android app to be installed and signed in.
/// Supply [runtimeBundles] when loading the native SDK on demand, or compile
/// the AAR directly into your Android app.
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

  /// Ensures either the bundled SDK or a downloaded runtime is loaded.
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
