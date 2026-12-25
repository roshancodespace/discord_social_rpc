# discord_social_rpc

Lightweight Flutter plugin for Discord Rich Presence on Android using the official Discord Social SDK (1.10+).

Supports both **unauthenticated RPC** (zero login when the Discord app is installed) and **OAuth2 + PKCE** (for linked accounts and presence without the Discord app).

## Features

- Unauthenticated Rich Presence on Android (`SetApplicationId` + `UpdateRichPresence`)
- OAuth2 + PKCE (`loginWithOAuth`, `authorize`, `exchangeCode`, `refreshToken`, `connectWithToken`, `revokeToken`)
- Connection status stream (`statusStream`, `getStatus`) and current user (`getCurrentUser`)
- Optional on-demand runtime download with SHA-256 verification and cleanup
- Optional compile-time AAR integration (builds cleanly when the SDK is absent)
- No proprietary Discord SDK binaries committed to the repo

## Installation

```yaml
dependencies:
  discord_social_rpc:
    git:
      url: https://github.com/roshancodespace/discord_social_rpc.git
```

## Usage

### Unauthenticated (Discord app installed)

```dart
final rpc = DiscordSocialRpc();

if (rpc.isSupported && await rpc.isDiscordAppInstalled()) {
  if (await rpc.initialize('YOUR_DISCORD_APPLICATION_ID')) {
    await rpc.updateActivity(
      DiscordActivity(
        name: 'ShonenX',
        type: DiscordActivityType.watching,
        details: 'One Piece',
        state: 'Episode 7',
      ),
    );
  }
}
```

### OAuth2 + PKCE (Public Client)

```dart
final tokens = await rpc.loginWithOAuth('YOUR_DISCORD_APPLICATION_ID');
final user = await rpc.getCurrentUser();
```

For confidential clients, call `authorize()` and send `code`, `redirectUri`, and `codeVerifier` to your backend instead of calling `exchangeCode()`.

See [example/main.dart](example/main.dart) and [docs/setup.md](docs/setup.md).

## License

MIT — see [LICENSE](LICENSE).
