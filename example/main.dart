import 'dart:ffi';

import 'package:discord_social_rpc/discord_social_rpc.dart';

Future<void> main() async {
  // Replace with your own hosted bundle URLs and SHA-256 hashes if loading
  // the SDK on demand instead of compiling the AAR into your app.
  final rpc = DiscordSocialRpc(
    runtimeBundles: {
      Abi.androidArm64: DiscordRuntimeSpec(
        abi: 'arm64-v8a',
        url: Uri.parse('https://example.com/discord-sdk-arm64-v8a.zip'),
        sha256: 'REPLACE_WITH_SHA256',
        version: '1.11.25943',
        entries: const {
          'libdiscord_partner_sdk.so': 'libdiscord_partner_sdk.so',
        },
      ),
    },
  );

  try {
    if (!rpc.isSupported) return;

    final installed = await rpc.isDiscordAppInstalled();
    if (!installed) return;

    final ready = await rpc.ensureRuntimeLoaded();
    if (!ready) {
      await rpc.runtime?.download();
    }

    final ok = await rpc.initialize('YOUR_DISCORD_APPLICATION_ID');
    if (!ok) return;

    await rpc.updateActivity(
      DiscordActivity(
        name: 'ShonenX',
        type: DiscordActivityType.watching,
        details: 'One Piece',
        state: 'Episode 7',
        timestamps: DiscordActivityTimestamps.fromMilliseconds(
          startMs: DateTime.now().millisecondsSinceEpoch,
        ),
        assets: const DiscordActivityAssets(
          largeImage: 'https://example.com/cover.png',
          largeText: 'One Piece',
        ),
        buttons: const [
          DiscordActivityButton(
            label: 'View Anime',
            url: 'https://anilist.co/anime/21',
          ),
        ],
      ),
    );
  } finally {
    await rpc.dispose();
  }
}
