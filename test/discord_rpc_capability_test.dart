import 'package:discord_social_rpc/discord_social_rpc.dart';
import 'package:flutter_test/flutter_test.dart';

void main() {
  test('official RPC package selects localRpc transport', () {
    final cap = DiscordRpcCapability.fromMap({
      'isDiscordInstalled': true,
      'isOfficialRpcAvailable': true,
      'rpcServicePackages': ['com.discord'],
      'isBundled': true,
      'isNativeReady': true,
    });
    expect(cap.hasAnyRpcService, isTrue);
    expect(cap.hasThirdPartyRpcOnly, isFalse);
    expect(cap.recommendedTransport, DiscordRpcTransport.localRpc);
  });

  test('third-party RPC package falls back to oauth transport', () {
    final cap = DiscordRpcCapability.fromMap({
      'isDiscordInstalled': true,
      'isOfficialRpcAvailable': false,
      'rpcServicePackages': ['com.discord.custom'],
      'isBundled': true,
      'isNativeReady': false,
    });
    expect(cap.hasAnyRpcService, isTrue);
    expect(cap.hasThirdPartyRpcOnly, isTrue);
    expect(cap.recommendedTransport, DiscordRpcTransport.oauth);
  });

  test('installed Discord without RPC service recommends oauth when ready', () {
    final cap = DiscordRpcCapability.fromMap({
      'isDiscordInstalled': true,
      'isOfficialRpcAvailable': false,
      'rpcServicePackages': <String>[],
      'isBundled': true,
      'isNativeReady': true,
    });
    expect(cap.hasAnyRpcService, isFalse);
    expect(cap.hasThirdPartyRpcOnly, isFalse);
    expect(cap.recommendedTransport, DiscordRpcTransport.oauth);
  });

  test('missing SDK and RPC service returns unavailable', () {
    const cap = DiscordRpcCapability();
    expect(cap.recommendedTransport, DiscordRpcTransport.unavailable);
  });
}
