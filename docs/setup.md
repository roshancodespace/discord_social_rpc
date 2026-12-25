# Android SDK Setup

The full Discord Social SDK zip is ~750 MB because it bundles debug symbols, Krisp noise cancellation, and desktop/iOS builds. Only `lib/release/discord_partner_sdk.aar` (~30 MB total) is needed:

| ABI | Raw `libdiscord_partner_sdk.so` | Zipped |
|---|---|---|
| `arm64-v8a` | 8.4 MB | 3.6 MB |
| `armeabi-v7a` | 5.4 MB | 3.0 MB |
| `x86_64` | 9.0 MB | 3.8 MB |

The AAR also contains `libs/discord_partner_sdk.jar` (59 KB) and `libs/libwebrtc.jar` (485 KB). Voice permissions and `ForegroundService` are stripped automatically.

## Option 1: Compile-time bundled

Copy `discord_partner_sdk.aar` to `android/libs/discord_partner_sdk.aar`, or pass:

```bash
flutter build apk -PdiscordSocialSdkAar=/path/to/discord_partner_sdk.aar
```

## Option 2: On-demand runtime download

```bash
unzip -j discord_partner_sdk.aar "jni/arm64-v8a/libdiscord_partner_sdk.so"
zip -9 discord-sdk-arm64-v8a.zip libdiscord_partner_sdk.so
sha256sum discord-sdk-arm64-v8a.zip
```

Pass the hosted URL and SHA-256 hash in `DiscordSocialRpc(runtimeBundles: ...)` as shown in [example/main.dart](../example/main.dart).

## OAuth2 + PKCE Setup

In the Discord Developer Portal for your application:

1. Enable **Discord Social SDK**.
2. Under **OAuth2 → Redirects**, add `discord-YOUR_APP_ID:/authorize/callback`.
3. Enable **Public Client** if calling `loginWithOAuth()` directly on device (confidential clients can call `authorize()` and exchange the code server-side with `codeVerifier`).

Add the callback activity in your app's `android/app/src/main/AndroidManifest.xml`:

```xml
<activity
    android:name="com.discord.socialsdk.AuthenticationActivity"
    android:exported="true"
    android:launchMode="singleTask"
    android:theme="@android:style/Theme.Translucent.NoTitleBar">
    <intent-filter>
        <action android:name="android.intent.action.VIEW" />
        <category android:name="android.intent.category.DEFAULT" />
        <category android:name="android.intent.category.BROWSABLE" />
        <data android:scheme="discord-YOUR_APP_ID" />
    </intent-filter>
</activity>
```

> Note: Check Discord's Social SDK Terms before redistributing any SDK binary outside your app.
