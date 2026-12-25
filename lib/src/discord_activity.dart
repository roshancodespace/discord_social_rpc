enum DiscordActivityType {
  playing(0),
  streaming(1),
  listening(2),
  watching(3),
  custom(4),
  competing(5);

  final int value;
  const DiscordActivityType(this.value);
}

enum DiscordStatusDisplayType {
  name(0),
  state(1),
  details(2);

  final int value;
  const DiscordStatusDisplayType(this.value);
}

class DiscordActivityTimestamps {
  final int? startSeconds;
  final int? endSeconds;

  const DiscordActivityTimestamps({this.startSeconds, this.endSeconds});

  /// Convenience constructor from Unix millisecond timestamps.
  factory DiscordActivityTimestamps.fromMilliseconds({
    int? startMs,
    int? endMs,
  }) => DiscordActivityTimestamps(
    startSeconds: startMs != null ? startMs ~/ 1000 : null,
    endSeconds: endMs != null ? endMs ~/ 1000 : null,
  );

  Map<String, dynamic> toMap() => {
    if (startSeconds != null) 'start': startSeconds,
    if (endSeconds != null) 'end': endSeconds,
  };
}

class DiscordActivityAssets {
  final String? largeImage;
  final String? largeText;
  final String? largeUrl;
  final String? smallImage;
  final String? smallText;
  final String? smallUrl;

  const DiscordActivityAssets({
    this.largeImage,
    this.largeText,
    this.largeUrl,
    this.smallImage,
    this.smallText,
    this.smallUrl,
  });

  Map<String, dynamic> toMap() => {
    if (largeImage != null && largeImage!.isNotEmpty) 'largeImage': largeImage,
    if (largeText != null && largeText!.isNotEmpty) 'largeText': largeText,
    if (largeUrl != null && largeUrl!.isNotEmpty) 'largeUrl': largeUrl,
    if (smallImage != null && smallImage!.isNotEmpty) 'smallImage': smallImage,
    if (smallText != null && smallText!.isNotEmpty) 'smallText': smallText,
    if (smallUrl != null && smallUrl!.isNotEmpty) 'smallUrl': smallUrl,
  };
}

class DiscordActivityButton {
  final String label;
  final String url;

  const DiscordActivityButton({required this.label, required this.url});

  Map<String, dynamic> toMap() => {'label': label, 'url': url};
}

class DiscordActivity {
  final String? name;
  final DiscordActivityType type;
  final DiscordStatusDisplayType? statusDisplayType;
  final String? details;
  final String? detailsUrl;
  final String? state;
  final String? stateUrl;
  final DiscordActivityTimestamps? timestamps;
  final DiscordActivityAssets? assets;
  final List<DiscordActivityButton> buttons;

  const DiscordActivity({
    this.name,
    this.type = DiscordActivityType.playing,
    this.statusDisplayType,
    this.details,
    this.detailsUrl,
    this.state,
    this.stateUrl,
    this.timestamps,
    this.assets,
    this.buttons = const [],
  });

  Map<String, dynamic> toMap() => {
    if (name != null && name!.isNotEmpty) 'name': name,
    'type': type.value,
    if (statusDisplayType != null)
      'statusDisplayType': statusDisplayType!.value,
    if (details != null && details!.isNotEmpty) 'details': details,
    if (detailsUrl != null && detailsUrl!.isNotEmpty) 'detailsUrl': detailsUrl,
    if (state != null && state!.isNotEmpty) 'state': state,
    if (stateUrl != null && stateUrl!.isNotEmpty) 'stateUrl': stateUrl,
    if (timestamps != null) 'timestamps': timestamps!.toMap(),
    if (assets != null) 'assets': assets!.toMap(),
    // Discord allows at most two buttons per activity.
    if (buttons.isNotEmpty)
      'buttons': buttons.take(2).map((b) => b.toMap()).toList(),
  };
}
