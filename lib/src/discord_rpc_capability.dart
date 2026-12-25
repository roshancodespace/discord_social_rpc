enum DiscordRpcTransport {
  localRpc,
  oauth,
  unavailable,
}

class DiscordRpcCapability {
  final bool isDiscordInstalled;
  final bool isOfficialRpcAvailable;
  final List<String> rpcServicePackages;
  final bool isBundled;
  final bool isNativeReady;

  const DiscordRpcCapability({
    this.isDiscordInstalled = false,
    this.isOfficialRpcAvailable = false,
    this.rpcServicePackages = const [],
    this.isBundled = false,
    this.isNativeReady = false,
  });

  bool get hasAnyRpcService => rpcServicePackages.isNotEmpty;

  bool get hasThirdPartyRpcOnly => hasAnyRpcService && !isOfficialRpcAvailable;

  DiscordRpcTransport get recommendedTransport {
    if (isOfficialRpcAvailable) return DiscordRpcTransport.localRpc;
    if (isNativeReady || isBundled) return DiscordRpcTransport.oauth;
    return DiscordRpcTransport.unavailable;
  }

  factory DiscordRpcCapability.fromMap(Map<Object?, Object?> map) {
    final rawPackages = map['rpcServicePackages'];
    final packages = rawPackages is List
        ? rawPackages.whereType<String>().toList(growable: false)
        : const <String>[];
    return DiscordRpcCapability(
      isDiscordInstalled: map['isDiscordInstalled'] == true,
      isOfficialRpcAvailable: map['isOfficialRpcAvailable'] == true,
      rpcServicePackages: packages,
      isBundled: map['isBundled'] == true,
      isNativeReady: map['isNativeReady'] == true,
    );
  }
}
