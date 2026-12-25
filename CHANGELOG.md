# Changelog

## 0.2.0

- Added OAuth2 + PKCE support on Android (`authorize`, `exchangeCode`, `refreshToken`, `loginWithOAuth`, `connectWithToken`, `disconnect`, `revokeToken`).
- Added connection status (`getStatus`, `statusStream`) and current user lookup (`getCurrentUser`).
- Included `androidx.browser:browser:1.8.0` when bundling the AAR and kept `AuthenticationActivity` enabled in the manifest.

## 0.1.0

- Initial Android unauthenticated Rich Presence API using Discord Social SDK 1.10+.
- Optional runtime bundle downloader with SHA-256 verification and cleanup.
- Optional compile-time AAR/CMake hook that builds cleanly when the SDK is absent.
