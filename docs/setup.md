# Android SDK Setup

The full Discord Social SDK zip is ~750 MB because it bundles debug symbols, Krisp noise cancellation, and desktop/iOS builds. The actual Android release binary is much smaller.

From `DiscordSocialSdk-1.11.25943.zip`, only `lib/release/discord_partner_sdk.aar` (~30 MB total) is needed:

| ABI | Raw `libdiscord_partner_sdk.so` | Zipped |
|---|---|---|
| `arm64-v8a` | 8.4 MB | 3.6 MB |
| `armeabi-v7a` | 5.4 MB | 3.0 MB |
| `x86_64` | 9.0 MB | 3.8 MB |

The AAR also contains two small Java jars (`libs/discord_partner_sdk.jar`, 59 KB, and `libs/libwebrtc.jar`, 485 KB). Voice/OAuth manifest entries are stripped automatically by this plugin.

## Option 1: Compile-time bundled (no download)

Copy `discord_partner_sdk.aar` to `android/libs/discord_partner_sdk.aar`, or pass:

```bash
flutter build apk -PdiscordSocialSdkAar=/path/to/discord_partner_sdk.aar
```

## Option 2: On-demand runtime download

Extract the ABI `.so` from `lib/release/discord_partner_sdk.aar`:

```bash
unzip -j discord_partner_sdk.aar "jni/arm64-v8a/libdiscord_partner_sdk.so"
zip -9 discord-sdk-arm64-v8a.zip libdiscord_partner_sdk.so
sha256sum discord-sdk-arm64-v8a.zip
```

Pass the hosted URL and SHA-256 hash in `DiscordSocialRpc(runtimeBundles: ...)` as shown in [example/main.dart](../example/main.dart).

> Note: `libdiscord_partner_sdk.so` also invokes `com.discord.socialsdk.DiscordRpcClient` and `com.discord.org.webrtc.ContextUtils` over JNI. For full unbundled runtime loading without the AAR at compile time, test the optional `classes.dex` (from `discord_partner_sdk.jar` + `libwebrtc.jar` via `d8`) on a real Android device, or compile the small jars while downloading only the `.so`. Always check Discord's Social SDK Terms before redistributing any SDK binary outside your app.
