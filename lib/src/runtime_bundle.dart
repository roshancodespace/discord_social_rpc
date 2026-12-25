import 'dart:async';
import 'dart:ffi';
import 'dart:io';

import 'package:archive/archive_io.dart';
import 'package:crypto/crypto.dart';
import 'package:path/path.dart' as p;
import 'package:path_provider/path_provider.dart';

/// Describes a downloadable Android native runtime bundle for one ABI.
///
/// The archive may be a `.zip`, `.jar`, or raw `.so` file. If [entries] is
/// empty, the downloaded file itself is copied as [primaryLibraryName].
class DiscordRuntimeSpec {
  final String abi;
  final Uri url;
  final String sha256;
  final String version;
  final int? estimatedSizeBytes;
  final Map<String, String> entries;
  final String primaryLibraryName;

  const DiscordRuntimeSpec({
    required this.abi,
    required this.url,
    required this.sha256,
    required this.version,
    this.estimatedSizeBytes,
    this.entries = const {},
    this.primaryLibraryName = 'libdiscord_partner_sdk.so',
  });
}

enum DiscordRuntimeStatus {
  checking,
  notConfigured,
  notDownloaded,
  downloading,
  extracting,
  ready,
  error,
}

class DiscordRuntimeState {
  final DiscordRuntimeStatus status;
  final double? progress;
  final int downloadedBytes;
  final int totalBytes;
  final String? directoryPath;
  final int? sizeBytes;
  final String? errorMessage;
  final bool isBundled;

  const DiscordRuntimeState({
    this.status = DiscordRuntimeStatus.checking,
    this.progress,
    this.downloadedBytes = 0,
    this.totalBytes = -1,
    this.directoryPath,
    this.sizeBytes,
    this.errorMessage,
    this.isBundled = false,
  });

  bool get isReady => status == DiscordRuntimeStatus.ready;
  bool get isBusy =>
      status == DiscordRuntimeStatus.checking ||
      status == DiscordRuntimeStatus.downloading ||
      status == DiscordRuntimeStatus.extracting;

  DiscordRuntimeState copyWith({
    DiscordRuntimeStatus? status,
    double? progress,
    bool clearProgress = false,
    int? downloadedBytes,
    int? totalBytes,
    String? directoryPath,
    bool clearDirectory = false,
    int? sizeBytes,
    bool clearSizeBytes = false,
    String? errorMessage,
    bool clearError = false,
    bool? isBundled,
  }) {
    return DiscordRuntimeState(
      status: status ?? this.status,
      progress: clearProgress ? null : (progress ?? this.progress),
      downloadedBytes: downloadedBytes ?? this.downloadedBytes,
      totalBytes: totalBytes ?? this.totalBytes,
      directoryPath: clearDirectory
          ? null
          : (directoryPath ?? this.directoryPath),
      sizeBytes: clearSizeBytes ? null : (sizeBytes ?? this.sizeBytes),
      errorMessage: clearError ? null : (errorMessage ?? this.errorMessage),
      isBundled: isBundled ?? this.isBundled,
    );
  }
}

/// Manages downloading, verifying, extracting, and deleting an optional
/// Android runtime bundle inside app-private storage.
class DiscordRuntimeManager {
  final Map<Abi, DiscordRuntimeSpec> bundles;
  final Future<Directory> Function()? storageDirectoryProvider;

  DiscordRuntimeManager({
    required this.bundles,
    this.storageDirectoryProvider,
  });

  static const _stampFileName = 'bundle.sha256';
  static const _bundleDirName = 'discord_social_rpc';

  DiscordRuntimeSpec? get currentSpec {
    if (!Platform.isAndroid) return null;
    return bundles[Abi.current()];
  }

  Future<Directory> _runtimeDir() async {
    final base = storageDirectoryProvider != null
        ? await storageDirectoryProvider!()
        : await getApplicationSupportDirectory();
    return Directory(p.join(base.path, _bundleDirName));
  }

  Future<String?> getInstalledDirectoryPath() async {
    final spec = currentSpec;
    if (spec == null) return null;

    final dir = await _runtimeDir();
    final stampFile = File(p.join(dir.path, _stampFileName));
    final primaryLib = File(p.join(dir.path, spec.primaryLibraryName));
    if (!await stampFile.exists() || !await primaryLib.exists()) {
      return null;
    }

    final stamp = (await stampFile.readAsString()).trim();
    if (stamp != spec.sha256.toLowerCase()) {
      return null;
    }
    return dir.path;
  }

  Future<int?> getInstalledSizeBytes() async {
    final path = await getInstalledDirectoryPath();
    if (path == null) return null;
    final dir = Directory(path);
    if (!await dir.exists()) return null;

    var total = 0;
    await for (final entity in dir.list(recursive: true, followLinks: false)) {
      if (entity is File && p.basename(entity.path) != _stampFileName) {
        total += await entity.length();
      }
    }
    return total;
  }

  Future<String> download({
    void Function(int received, int total)? onProgress,
    void Function()? onExtracting,
    String userAgent = 'discord_social_rpc',
  }) async {
    final spec = currentSpec;
    if (spec == null) {
      throw UnsupportedError(
        'No runtime bundle configured for ${Platform.operatingSystem}',
      );
    }

    final dir = await _runtimeDir();
    await dir.create(recursive: true);

    final partialFile = File(p.join(dir.path, 'download.partial'));
    final tempDir = Directory(p.join(dir.path, '_extract_tmp'));
    final stampFile = File(p.join(dir.path, _stampFileName));

    final client = HttpClient()
      ..connectionTimeout = const Duration(seconds: 30);

    try {
      final request = await client.getUrl(spec.url);
      request.headers.set(HttpHeaders.userAgentHeader, userAgent);
      final response = await request.close();
      if (response.statusCode != HttpStatus.ok) {
        throw HttpException(
          'Download failed (HTTP ${response.statusCode})',
          uri: spec.url,
        );
      }

      final total = response.contentLength;
      var received = 0;

      if (await partialFile.exists()) await partialFile.delete();
      final sink = partialFile.openWrite();
      try {
        await for (final chunk in response.timeout(
          const Duration(minutes: 5),
        )) {
          sink.add(chunk);
          received += chunk.length;
          onProgress?.call(received, total);
        }
        await sink.flush();
      } finally {
        await sink.close();
      }

      final actualHash = (await sha256.bind(partialFile.openRead()).first)
          .toString()
          .toLowerCase();
      final expectedHash = spec.sha256.toLowerCase();
      if (actualHash != expectedHash) {
        throw StateError(
          'Checksum mismatch for ${spec.abi}: expected $expectedHash, got $actualHash',
        );
      }

      onExtracting?.call();

      if (await tempDir.exists()) await tempDir.delete(recursive: true);
      await tempDir.create(recursive: true);

      if (spec.entries.isEmpty) {
        await partialFile.copy(p.join(tempDir.path, spec.primaryLibraryName));
      } else {
        await _extractArchive(partialFile, tempDir, spec.entries);
      }

      final extractedPrimary = File(
        p.join(tempDir.path, spec.primaryLibraryName),
      );
      if (!await extractedPrimary.exists()) {
        throw StateError(
          'Missing ${spec.primaryLibraryName} after extraction',
        );
      }

      await for (final entity in tempDir.list(followLinks: false)) {
        if (entity is! File) continue;
        final target = File(p.join(dir.path, p.basename(entity.path)));
        if (await target.exists()) await target.delete();
        await entity.rename(target.path);
      }

      await stampFile.writeAsString('$expectedHash\n', flush: true);
      return dir.path;
    } finally {
      client.close(force: true);
      if (await partialFile.exists()) await partialFile.delete();
      if (await tempDir.exists()) await tempDir.delete(recursive: true);
    }
  }

  Future<void> delete() async {
    final dir = await _runtimeDir();
    if (await dir.exists()) {
      await dir.delete(recursive: true);
    }
  }

  Future<void> _extractArchive(
    File archiveFile,
    Directory outputDir,
    Map<String, String> entries,
  ) async {
    final input = InputFileStream(archiveFile.path);
    final extracted = <String>{};
    try {
      final archive = ZipDecoder().decodeStream(input);
      for (final entry in archive) {
        if (!entry.isFile) continue;
        final targetName = entries[entry.name];
        if (targetName == null) continue;
        // Reject path traversal inside archive entry targets.
        final safeName = p.basename(targetName);
        final out = OutputFileStream(p.join(outputDir.path, safeName));
        try {
          entry.writeContent(out);
        } finally {
          await out.close();
        }
        extracted.add(entry.name);
      }
    } finally {
      await input.close();
    }

    final missing = entries.keys.where((k) => !extracted.contains(k)).toList();
    if (missing.isNotEmpty) {
      throw StateError('Missing archive entries: ${missing.join(', ')}');
    }
  }
}
