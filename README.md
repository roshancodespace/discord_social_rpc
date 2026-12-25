# discord_social_rpc

Lightweight Flutter plugin for unauthenticated Discord Rich Presence on Android using the official Discord Social SDK (1.10+).

No OAuth login, no tokens, no voice permissions. It talks directly to the installed Discord Android app and supports loading the SDK binary on demand so your base APK stays small.

## Features

- Unauthenticated Rich Presence on Android (`SetApplicationId` + `UpdateRichPresence`)
- Check if the Discord app is installed (`isDiscordAppInstalled()`)
- Optional on-demand runtime download with SHA-256 verification and cleanup
- Optional compile-time AAR integration (builds cleanly when the SDK is absent)
- No proprietary Discord SDK binaries committed to the repo

## Installation

Add `discord_social_rpc` as a git or path/submodule dependency in `pubspec.yaml`:

```yaml
dependencies:
  discord_social_rpc:
    git:
      url: https://github.com/roshancodespace/discord_social_rpc.git
```

## Usage

```dart
import 'dart:ffi';
import 'package:discord_social_rpc/discord_social_rpc.dart';

final rpc = DiscordSocialRpc(
  runtimeBundles: {
    Abi.androidArm64: DiscordRuntimeSpec(
      abi: 'arm64-v8a',
      url: Uri.parse('https://example.com/discord-sdk-arm64-v8a.zip'),
      sha256: 'YOUR_SHA256',
      version: '1.11.25943',
      entries: const {
        'libdiscord_partner_sdk.so': 'libdiscord_partner_sdk.so',
      },
    ),
  },
);

if (rpc.isSupported && await rpc.isDiscordAppInstalled()) {
  if (!await rpc.ensureRuntimeLoaded()) {
    await rpc.runtime?.download();
  }

  if (await rpc.initialize('YOUR_DISCORD_APPLICATION_ID')) {
    await rpc.updateActivity(
      DiscordActivity(
        name: 'ShonenX',
        type: DiscordActivityType.watching,
        details: 'One Piece',
        state: 'Episode 7',
        timestamps: DiscordActivityTimestamps.fromMilliseconds(
          startMs: DateTime.now().millisecondsSinceEpoch,
        ),
      ),
    );
  }
}
```

See [example/main.dart](example/main.dart) for a complete snippet and [docs/setup.md](docs/setup.md) for SDK setup details.

## Important Note

The Discord Social SDK is proprietary and is **not** included in this repository. Download it from the Discord Developer Portal and review Discord's Social SDK Terms before redistributing any SDK binary.

## License

MIT — see [LICENSE](LICENSE).
