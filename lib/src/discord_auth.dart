enum DiscordConnectionStatus {
  disconnected(0),
  connecting(1),
  connected(2),
  ready(3),
  reconnecting(4),
  disconnecting(5),
  httpWait(6);

  final int value;
  const DiscordConnectionStatus(this.value);

  static DiscordConnectionStatus fromValue(int? value) =>
      DiscordConnectionStatus.values.firstWhere(
        (s) => s.value == value,
        orElse: () => DiscordConnectionStatus.disconnected,
      );
}

class DiscordAuthorizationResult {
  final String code;
  final String redirectUri;
  final String codeVerifier;

  const DiscordAuthorizationResult({
    required this.code,
    required this.redirectUri,
    required this.codeVerifier,
  });

  factory DiscordAuthorizationResult.fromMap(Map<Object?, Object?> map) =>
      DiscordAuthorizationResult(
        code: map['code'] as String? ?? '',
        redirectUri: map['redirectUri'] as String? ?? '',
        codeVerifier: map['codeVerifier'] as String? ?? '',
      );
}

class DiscordTokenBundle {
  final String accessToken;
  final String refreshToken;
  final int tokenType;
  final int expiresIn;
  final String scopes;

  const DiscordTokenBundle({
    required this.accessToken,
    required this.refreshToken,
    this.tokenType = 1,
    this.expiresIn = 0,
    this.scopes = '',
  });

  factory DiscordTokenBundle.fromMap(Map<Object?, Object?> map) =>
      DiscordTokenBundle(
        accessToken: map['accessToken'] as String? ?? '',
        refreshToken: map['refreshToken'] as String? ?? '',
        tokenType: (map['tokenType'] as num?)?.toInt() ?? 1,
        expiresIn: (map['expiresIn'] as num?)?.toInt() ?? 0,
        scopes: map['scopes'] as String? ?? '',
      );

  Map<String, dynamic> toMap() => {
    'accessToken': accessToken,
    'refreshToken': refreshToken,
    'tokenType': tokenType,
    'expiresIn': expiresIn,
    'scopes': scopes,
  };
}

class DiscordUserInfo {
  final String id;
  final String username;
  final String? globalName;
  final String displayName;
  final String? avatarUrl;

  const DiscordUserInfo({
    required this.id,
    required this.username,
    this.globalName,
    required this.displayName,
    this.avatarUrl,
  });

  factory DiscordUserInfo.fromMap(Map<Object?, Object?> map) => DiscordUserInfo(
    id: map['id'] as String? ?? '',
    username: map['username'] as String? ?? '',
    globalName: map['globalName'] as String?,
    displayName: map['displayName'] as String? ?? '',
    avatarUrl: map['avatarUrl'] as String?,
  );
}
