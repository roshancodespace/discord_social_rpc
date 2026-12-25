import 'package:discord_social_rpc/discord_social_rpc.dart';
import 'package:flutter_test/flutter_test.dart';

void main() {
  test('converts millisecond timestamps to seconds', () {
    final ts = DiscordActivityTimestamps.fromMilliseconds(
      startMs: 1700000999,
      endMs: 1700005123,
    );
    expect(ts.toMap(), {'start': 1700000, 'end': 1700005});
  });

  test('caps buttons at two and skips empty fields', () {
    const activity = DiscordActivity(
      type: DiscordActivityType.watching,
      details: 'One Piece',
      state: '',
      buttons: [
        DiscordActivityButton(label: 'One', url: 'https://example.com/1'),
        DiscordActivityButton(label: 'Two', url: 'https://example.com/2'),
        DiscordActivityButton(label: 'Three', url: 'https://example.com/3'),
      ],
    );

    final map = activity.toMap();
    expect(map['type'], 3);
    expect(map['details'], 'One Piece');
    expect(map.containsKey('state'), isFalse);
    expect((map['buttons'] as List).length, 2);
  });
}
