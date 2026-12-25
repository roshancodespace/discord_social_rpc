import 'package:flutter/services.dart';
import 'package:plugin_platform_interface/plugin_platform_interface.dart';

import 'discord_activity.dart';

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
  Future<bool> isNativeReady();
  Future<bool> isBundled();
  Future<bool> loadRuntime(String directoryPath);
  Future<bool> initialize(String applicationId);
  Future<bool> updateActivity(DiscordActivity activity);
  Future<void> clearActivity();
  Future<void> dispose();
}

class MethodChannelDiscordSocialRpc extends DiscordSocialRpcPlatform {
  static const _channel = MethodChannel('com.roshancodespace/discord_social_rpc');

  @override
  Future<bool> isDiscordAppInstalled() async =>
      await _channel.invokeMethod<bool>('isDiscordAppInstalled') ?? false;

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
}
