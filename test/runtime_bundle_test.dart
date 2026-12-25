import 'dart:ffi';
import 'dart:io';

import 'package:archive/archive.dart';
import 'package:crypto/crypto.dart';
import 'package:discord_social_rpc/discord_social_rpc.dart';
import 'package:flutter_test/flutter_test.dart';

void main() {
  late HttpServer server;
  late Directory tempDir;

  setUp(() async {
    tempDir = await Directory.systemTemp.createTemp('discord_social_rpc_test_');
    server = await HttpServer.bind(InternetAddress.loopbackIPv4, 0);
  });

  tearDown(() async {
    await server.close(force: true);
    if (await tempDir.exists()) {
      await tempDir.delete(recursive: true);
    }
  });

  test('downloads, verifies checksum, extracts, and deletes zip bundle', () async {
    final fakeSo = 'fake-native-binary'.codeUnits;
    final archive = Archive()
      ..addFile(ArchiveFile('lib/arm64-v8a/libdiscord_partner_sdk.so', fakeSo.length, fakeSo));
    final zipBytes = ZipEncoder().encode(archive);
    final hash = sha256.convert(zipBytes).toString();

    server.listen((req) async {
      req.response.headers.contentType = ContentType.binary;
      req.response.contentLength = zipBytes.length;
      req.response.add(zipBytes);
      await req.response.close();
    });

    final manager = DiscordRuntimeManager(
      bundles: {
        Abi.current(): DiscordRuntimeSpec(
          abi: 'test-abi',
          url: Uri.parse('http://127.0.0.1:${server.port}/bundle.zip'),
          sha256: hash,
          version: '1.11.25943',
          entries: const {
            'lib/arm64-v8a/libdiscord_partner_sdk.so': 'libdiscord_partner_sdk.so',
          },
        ),
      },
      storageDirectoryProvider: () async => tempDir,
    );

    if (!Platform.isAndroid) {
      expect(manager.currentSpec, isNull);
      return;
    }

    final dirPath = await manager.download();
    expect(File('$dirPath/libdiscord_partner_sdk.so').existsSync(), isTrue);
    expect(await manager.getInstalledSizeBytes(), fakeSo.length);
    await manager.delete();
    expect(await manager.getInstalledDirectoryPath(), isNull);
  });
}
