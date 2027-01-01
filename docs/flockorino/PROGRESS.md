# Flockorino progress

Plan: https://claude.ai/artifact/8dVd4UpZ1BzNi4LWuF74YJ
Base: EEVA-inc/Moltorino `5af39aa5` (tag `flockorino-baseline`). `chatterino7` stays an untouched copy of upstream.

## Stages
- [x] 1 Analysis and plan (approved)
- [x] 2 Git and branding
- [x] 3 Card catalog
- [x] 4 Detection and name matching
- [x] 5 Artwork loading and caching
- [x] 6 Expandable preview UI
- [x] 7 Settings, final testing, Opus review

## Decisions
- Own data folder `Flockorino`, credential prefix and autostart entry. First plain launch offers to copy Settings and Themes from Moltorino/Chatterino.
- Automatic updates are off (`getMoltorinoUpdater()->init(false)`): the feed is Moltorino's.
- Internal names (`chatterino`, `Moltorino*` classes, file formats, theme keys, moltorino.com services) are unchanged to keep upstream merges easy.
- Card lookup: local catalog, then the player's collection page, cached into the catalog. Artwork ID comes from `data-detail-art`, never `data-gp-card-id`.
- The browser extension host registration is still `com.chatterino.chatterino`, shared with Chatterino and Moltorino.
- Icon and About logo are placeholders.

## Baseline test state (unmodified upstream, Linux, Qt 6.8.4)
- App builds with `-DCHATTERINO_NO_AVIF_PLUGIN=ON`. Ubuntu's Qt 6.4 is too old.
- 29 of 60 files in `tests/src` do not compile (stale mocks against current source).
- The remaining files run 126 tests (network tests filtered out): 120 pass, 6 fail
  (`Emojis.Parse`, `YouTubeInnertubeParser.JewelsGift`, three `XDGDirectory.*`, `IncognitoBrowser.getPrivateSwitch`).
- `twitch-eventsub-ws-test` fails discovery: `tests/resources/messages` is missing upstream.
- Running the partial suite needs the failing files removed from `tests/CMakeLists.txt` and `main.cpp` updated for the
  `Settings(modes, args, dir)` constructor. Neither change is committed.
- Stage 2 result: same 120 pass and same 6 fail.

## Outstanding
- Windows x64 builds in GitHub Actions (`Build` workflow). The macOS and Ubuntu Docker jobs fail in dependency setup and
  linking (Homebrew install script; `boost::charconv` link error) and have not been fixed.
- Settings import prompt is untested with a real profile.
- New tests should go in their own target, since upstream's test binary does not build as it is.

## Card catalog
- `resources/adaptcards/catalog.json`: 429 cards. Add more with `tools/flockorino/import_cards.py --user NAME`.
- Incomplete: some checklist cards (e.g. Chug Jug) are not in it yet and rely on the collection-page lookup (Stage 5).
- Tests: `ninja flockorino-adaptcards-test` (16 pass).
- Unknown names: `CardArtService` reads the player's collection page, keeps only cards with real art and saves them in
  `<misc>/AdaptCards/learned.json`. A card the player has already sold will not be there.
- Art loads through the app's `Image` class (async, shared, disk cache). The live lookup was checked on screen.

## Opus review fixes
- Messages hidden by other settings (similar, restricted, blocked term) no longer get an arrow on an empty line.
- Opening cards also expands a message that the "collapse long messages" setting had cut off.
- Only PotatBotat messages allocate preview state; expired collection pages are dropped from memory.
- The large view reloads art that was unloaded while it was open. README describes Flockorino. Unneeded yasm CI step removed.
