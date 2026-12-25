import 'package:discord_social_rpc/discord_social_rpc.dart';
import 'package:flutter_test/flutter_test.dart';

void main() {
  test('maps connection status values and defaults safely', () {
    expect(DiscordConnectionStatus.fromValue(0), DiscordConnectionStatus.disconnected);
    expect(DiscordConnectionStatus.fromValue(3), DiscordConnectionStatus.ready);
    expect(DiscordConnectionStatus.fromValue(99), DiscordConnectionStatus.disconnected);
  });

  test('round-trips token bundle map', () {
    const bundle = DiscordTokenBundle(
      accessToken: 'access',
      refreshToken: 'refresh',
      tokenType: 1,
      expiresIn: 604800,
      scopes: 'openid sdk.social_layer_presence',
    );
    final parsed = DiscordTokenBundle.fromMap(bundle.toMap());
    expect(parsed.accessToken, 'access');
    expect(parsed.refreshToken, 'refresh');
    expect(parsed.tokenType, 1);
    expect(parsed.expiresIn, 604800);
    expect(parsed.scopes, 'openid sdk.social_layer_presence');
  });

  test('parses auth result and user info maps', () {
    final auth = DiscordAuthorizationResult.fromMap({
      'code': 'abc',
      'redirectUri': 'discord-123:/authorize/callback',
      'codeVerifier': 'xyz',
    });
    expect(auth.code, 'abc');
    expect(auth.codeVerifier, 'xyz');

    final user = DiscordUserInfo.fromMap({
      'id': '42',
      'username': 'roshan',
      'globalName': 'Roshan',
      'displayName': 'Roshan',
      'avatarUrl': 'https://cdn.discordapp.com/avatars/42/a.png',
    });
    expect(user.id, '42');
    expect(user.username, 'roshan');
  });
}
