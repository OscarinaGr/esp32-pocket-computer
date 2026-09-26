// #include "mp3_player.h"
// #include "../config.h"
// #include "../core/navigation.h"

// #include "esp_heap_caps.h"

// #include "../services/audio.h"

// #include "../hardware/display.h"
// #include "../hardware/sd_card.h"
// #include "../hardware/keypad.h"
// #include "../hardware/joystick.h"

// #include <SD.h>

// #include "AudioTools.h"
// #include "AudioTools/Communication/A2DPStream.h"
// #include "AudioTools/AudioCodecs/CodecMP3Helix.h"

// // If your installed AudioTools version keeps its classes under a
// // namespace instead of exposing them globally (audio.cpp's usage of
// // A2DPStream/MP3DecoderHelix/StreamCopy suggests it doesn't need one),
// // uncomment:
// // using namespace audio_tools;

// // ============================================================
// // CONFIG
// // ============================================================

// #define MUSIC_ROOT              "/music"
// #define MAX_PLAYLISTS           16
// #define MAX_TRACKS              64
// #define NAME_LEN                32
// #define LIST_VISIBLE_ROWS       5
// #define ASSUMED_BITRATE_KBPS    128     // used only to estimate duration/seek offsets
// #define SCROLL_INTERVAL_MS      300
// #define VOLUME_STEP             0.1f

// // ============================================================
// // STATE
// // ============================================================

// enum PlayerScreen { SCREEN_PLAYLIST_MENU, SCREEN_TRACK_MENU, SCREEN_NOW_PLAYING };
// enum PlaybackState { STATE_STOPPED, STATE_PLAYING, STATE_PAUSED };

// // ---- Playlists (folders under /music) ----
// static char playlistNames[MAX_PLAYLISTS][NAME_LEN];
// static int  playlistCount = 0;

// // ---- Tracks in the currently loaded playlist ----
// static char trackNames[MAX_TRACKS][NAME_LEN];
// static int  trackCount = 0;
// static int  currentPlaylistIndex = -1;
// static int  currentTrackIndex = -1;

// // NOTE: loading a playlist (e.g. to browse it) replaces trackNames for
// // both browsing and playback. If you browse a different folder while a
// // track is playing, Next/Previous will start following the newly
// // browsed folder instead of the one currently playing. Select a track
// // (or press Back without selecting) to avoid that if it matters to you.

// static int shuffleOrder[MAX_TRACKS];
// static int shufflePos = 0;
// static int consecutiveOpenFailures = 0;

// // ---- Menu cursors ----
// static int cursorPlaylist = 0;
// static int cursorTrack = 0;

// static PlayerScreen   currentScreen  = SCREEN_PLAYLIST_MENU;
// static PlaybackState  playbackState  = STATE_STOPPED;
// static RepeatMode     repeatMode     = REPEAT_OFF;

// static bool shuffleEnabled    = false;
// static bool shuffleAllEnabled = false;

// static float volumeLevel      = 0.7f;
// static bool  muted            = false;

// static int speedMultiplier = 1;   // 1 or 2
// static int baseSampleRate  = 0;   // captured from the file once decoding starts

// // ---- Timing ----
// static unsigned long trackStartMillis  = 0;
// static unsigned long pausedAccumMillis = 0;
// static unsigned long pauseStartMillis  = 0;

// // ---- Scrolling track title ----
// static int           scrollOffset     = 0;
// static unsigned long lastScrollMillis = 0;

// static void printAudioHeap(const char* label) {
//     Serial.printf(
//         "[AUDIO HEAP] %s | free=%u | largest=%u | min=%u\n",
//         label,
//         ESP.getFreeHeap(),
//         heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
//         ESP.getMinFreeHeap()
//     );
// }

// // ============================================================
// // AUDIO PIPELINE (owned by this file)
// // ============================================================
// //
// // IMPORTANT:
// // These audio objects must NOT be global.
// //
// // MP3DecoderHelix has a constructor that can crash during ESP32
// // global initialization. Therefore all audio pipeline objects are
// // function-local statics and are created only when the MP3 player
// // actually initializes.
// //
// // ============================================================

// static MP3DecoderHelix& getPlayerDecoder() {

//     static MP3DecoderHelix playerDecoder;

//     return playerDecoder;
// }


// static VolumeStream& getVolumeOut() {

//     static VolumeStream volumeOut(
//         getBluetoothOutput()
//     );

//     return volumeOut;
// }


// static EncodedAudioStream& getPlayerDecoderStream() {

//     static EncodedAudioStream playerDecoderStream(
//         &getVolumeOut(),
//         &getPlayerDecoder()
//     );

//     return playerDecoderStream;
// }


// static StreamCopy& getPlayerCopier() {

//     static StreamCopy playerCopier;

//     return playerCopier;
// }

// static File playerFile;

// // ============================================================
// // FORWARD DECLARATIONS
// // ============================================================

// static void   scanPlaylists();
// static void   loadPlaylist(int index);
// static bool   isMp3(const String& name);

// static void   startTrack(int index);
// static void   stopPlayback();
// static void   pausePlayback();
// static void   resumePlayback();
// static void   playNext();
// static void   playPrevious();
// static void   goToNextIndex();
// static void   goToPrevIndex();
// static void   playRandomAcrossLibrary();
// static void   seekBy(int deltaSeconds);

// static void   buildShuffleOrder();
// static void   toggleShuffle();

// static void   volumeUp();
// static void   volumeDown();
// static void   applyVolume();
// static void   toggleMute();

// static void   toggleSpeed();
// static void   applySpeed();
// static void   captureBaseSampleRateIfNeeded();

// static void   resetScrollState();
// static void   updateScrollState();
// static String getScrolledTrackName();

// static unsigned long getElapsedSeconds();
// static unsigned long getEstimatedDurationSeconds();
// static String         formatTime(unsigned long totalSeconds);

// static void handlePlaylistMenuInput(PlayerAction action);
// static void handleTrackMenuInput(PlayerAction action);
// static void handleNowPlayingInput(PlayerAction action);

// static void drawPlaylistMenu();
// static void drawTrackMenu();
// static void drawNowPlaying();
// static void drawListWindow(const char list[][NAME_LEN], int count, int cursor);
// static void drawVolumeBar(int x, int y, int w, int h);


// // ============================================================
// // PLAYLIST / TRACK SCANNING
// // ============================================================

// static bool isMp3(const String& name) {
//     String lower = name;
//     lower.toLowerCase();
//     return lower.endsWith(".mp3");
// }
// static void scanPlaylists() {

//     String names[MAX_PLAYLISTS];
//     bool   isDir[MAX_PLAYLISTS];
//     int    count = 0;

//     if (!sdListDirectory(MUSIC_ROOT, names, isDir, MAX_PLAYLISTS, count)) {
//         Serial.println("PLAYER: /music not found on SD card");
//         playlistCount = 0;
//         return;
//     }

//     Serial.printf("PLAYER: /music contains %d entries\n", count);

//     for (int i = 0; i < count; i++) {
//         Serial.printf(
//             "  [%d] %s | %s\n",
//             i,
//             names[i].c_str(),
//             isDir[i] ? "DIRECTORY" : "FILE"
//         );
//     }

//     playlistCount = 0;

//     for (int i = 0; i < count && playlistCount < MAX_PLAYLISTS; i++) {
//         if (isDir[i]) {
//             names[i].toCharArray(
//                 playlistNames[playlistCount],
//                 NAME_LEN
//             );

//             playlistCount++;
//         }
//     }
// }

// static void loadPlaylist(int index) {

//     if (index < 0 || index >= playlistCount) return;

//     String names[MAX_TRACKS];
//     bool   isDir[MAX_TRACKS];
//     int    count = 0;

//     String path = String(MUSIC_ROOT) + "/" + playlistNames[index];

//     sdListDirectory(path.c_str(), names, isDir, MAX_TRACKS, count);

//     trackCount = 0;

//     for (int i = 0; i < count && trackCount < MAX_TRACKS; i++) {
//         if (!isDir[i] && isMp3(names[i])) {
//             names[i].toCharArray(trackNames[trackCount], NAME_LEN);
//             trackCount++;
//         }
//     }

//     currentPlaylistIndex = index;
//     currentTrackIndex = -1;
//     shufflePos = 0;

//     buildShuffleOrder();
// }


// // ============================================================
// // PLAYBACK CONTROL
// // ============================================================

// static bool audioPipelineInitialized = false;

// static void initPlayerPipeline() {

//     if (audioPipelineInitialized) return;

//     getVolumeOut().begin();

//     Serial.println("[AUDIO HEAP] checking integrity...");
//     heap_caps_check_integrity_all(true);

//     Serial.printf(
//         "[AUDIO HEAP] before Decoder | free=%u | largest=%u | min=%u\n",
//         ESP.getFreeHeap(),
//         heap_caps_get_largest_free_block(MALLOC_CAP_8BIT),
//         ESP.getMinFreeHeap()
//     );

//     Serial.printf(
//         "[AUDIO HEAP] INTERNAL | free=%u | largest=%u\n",
//         heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
//         heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL)
//     );

//     Serial.printf(
//         "[AUDIO HEAP] 8BIT | free=%u | largest=%u\n",
//         heap_caps_get_free_size(MALLOC_CAP_8BIT),
//         heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)
//     );

//     esp_err_t err = esp_bt_controller_mem_release(ESP_BT_MODE_BLE);
//     Serial.printf("BLE mem release: %s\n", esp_err_to_name(err));

//     getPlayerDecoderStream().begin();

//     audioPipelineInitialized = true;
// }

// static void startTrack(int index) {

//     if (index < 0 || index >= trackCount || currentPlaylistIndex < 0) return;

//     if (playerFile) playerFile.close();

//     String path = String(MUSIC_ROOT) + "/" +
//                   playlistNames[currentPlaylistIndex] + "/" +
//                   trackNames[index];

//     playerFile = SD.open(path.c_str());

//     if (!playerFile) {

//         Serial.print("PLAYER: could not open ");
//         Serial.println(path);

//         consecutiveOpenFailures++;

//         if (consecutiveOpenFailures >= trackCount) {
//             Serial.println("PLAYER: no playable files in this playlist");
//             stopPlayback();
//             consecutiveOpenFailures = 0;
//             return;
//         }

//         currentTrackIndex = index;
//         goToNextIndex();
//         return;
//     }

//     consecutiveOpenFailures = 0;
//     currentTrackIndex = index;
//     baseSampleRate = 0;

    
    
//     printAudioHeap("before Bluetooth");

//     initAudio();

//     printAudioHeap("after Bluetooth");

//     initPlayerPipeline();

//     printAudioHeap("after getVolume and Decoder");

//     trackStartMillis = millis();
//     pausedAccumMillis = 0;
//     playbackState = STATE_PLAYING;

//     applyVolume();
//     resetScrollState();

//     Serial.print("PLAYER: playing ");
//     Serial.println(path);
// }

// static void stopPlayback() {
//     if (playerFile) playerFile.close();
//     playbackState = STATE_STOPPED;
// }

// static void pausePlayback() {
//     if (playbackState != STATE_PLAYING) return;
//     playbackState = STATE_PAUSED;
//     pauseStartMillis = millis();
// }

// static void resumePlayback() {
//     if (playbackState != STATE_PAUSED) return;
//     pausedAccumMillis += millis() - pauseStartMillis;
//     playbackState = STATE_PLAYING;
// }

// static void goToNextIndex() {

//     if (trackCount == 0) { stopPlayback(); return; }

//     if (shuffleEnabled) {

//         shufflePos++;

//         if (shufflePos >= trackCount) {
//             if (repeatMode == REPEAT_ALL) {
//                 shufflePos = 0;
//                 buildShuffleOrder();
//             } else {
//                 stopPlayback();
//                 return;
//             }
//         }

//         startTrack(shuffleOrder[shufflePos]);

//     } else {

//         int next = currentTrackIndex + 1;

//         if (next >= trackCount) {
//             if (repeatMode == REPEAT_ALL) {
//                 next = 0;
//             } else {
//                 stopPlayback();
//                 return;
//             }
//         }

//         startTrack(next);
//     }
// }

// static void goToPrevIndex() {

//     if (trackCount == 0) { stopPlayback(); return; }

//     if (shuffleEnabled) {

//         shufflePos--;

//         if (shufflePos < 0) {
//             shufflePos = (repeatMode == REPEAT_ALL) ? trackCount - 1 : 0;
//         }

//         startTrack(shuffleOrder[shufflePos]);

//     } else {

//         int prev = currentTrackIndex - 1;

//         if (prev < 0) {
//             prev = (repeatMode == REPEAT_ALL) ? trackCount - 1 : 0;
//         }

//         startTrack(prev);
//     }
// }

// static void playRandomAcrossLibrary() {

//     if (playlistCount == 0) return;

//     int randomPlaylist = random(0, playlistCount);
//     loadPlaylist(randomPlaylist);

//     if (trackCount == 0) return;

//     int randomTrack = random(0, trackCount);
//     shufflePos = randomTrack;

//     startTrack(randomTrack);
// }

// static void playNext() {
//     if (repeatMode == REPEAT_ONE) { startTrack(currentTrackIndex); return; }
//     if (shuffleAllEnabled) { playRandomAcrossLibrary(); return; }
//     goToNextIndex();
// }

// static void playPrevious() {

//     if (trackCount == 0) return;

//     // A few seconds into the track: restart it instead of jumping back -
//     // matches how most hardware MP3 players behave.
//     if (getElapsedSeconds() > 3) {
//         startTrack(currentTrackIndex);
//         return;
//     }

//     if (shuffleAllEnabled) { playRandomAcrossLibrary(); return; }

//     goToPrevIndex();
// }

// static void seekBy(int deltaSeconds) {

//     if (!playerFile || playbackState == STATE_STOPPED) return;

//     long bytesPerSecond = (ASSUMED_BITRATE_KBPS * 1000L) / 8L;
//     long deltaBytes = (long)deltaSeconds * bytesPerSecond;

//     long newPos = (long)playerFile.position() + deltaBytes;
//     newPos = constrain(newPos, 0L, (long)playerFile.size());

//     playerFile.seek(newPos);

//     unsigned long newElapsedMs =
//         (unsigned long)((float)newPos / (float)bytesPerSecond * 1000.0f);

//     trackStartMillis = millis() - (newElapsedMs / speedMultiplier);
//     pausedAccumMillis = 0;

//     // The Helix decoder re-syncs at the next valid MP3 frame header, so a
//     // brief click or gap right after seeking is normal and expected -
//     // this isn't sample-accurate seeking, just a close approximation.
// }


// // ============================================================
// // SHUFFLE
// // ============================================================

// static void buildShuffleOrder() {

//     for (int i = 0; i < trackCount; i++) shuffleOrder[i] = i;

//     for (int i = trackCount - 1; i > 0; i--) {
//         int j = random(0, i + 1);
//         int tmp = shuffleOrder[i];
//         shuffleOrder[i] = shuffleOrder[j];
//         shuffleOrder[j] = tmp;
//     }
// }

// static void toggleShuffle() {

//     shuffleEnabled = !shuffleEnabled;

//     if (shuffleEnabled) {

//         buildShuffleOrder();

//         // Line up shufflePos with whatever is currently playing so
//         // playback continues smoothly instead of jumping tracks.
//         for (int i = 0; i < trackCount; i++) {
//             if (shuffleOrder[i] == currentTrackIndex) {
//                 shufflePos = i;
//                 break;
//             }
//         }
//     }
// }


// // ============================================================
// // VOLUME
// // ============================================================

// static void applyVolume() {
//     // VolumeStream applies a software gain before audio reaches the
//     // Bluetooth A2DP output. If your AudioTools version names this
//     // method differently, adjust here.
//     getVolumeOut().setVolume(muted ? 0.0f : volumeLevel);
// }

// static void volumeUp() {
//     muted = false;
//     volumeLevel = min(1.0f, volumeLevel + VOLUME_STEP);
//     applyVolume();
// }

// static void volumeDown() {
//     muted = false;
//     volumeLevel = max(0.0f, volumeLevel - VOLUME_STEP);
//     applyVolume();
// }

// static void toggleMute() {
//     muted = !muted;
//     applyVolume();
// }


// // ============================================================
// // SPEED (1x / 2x)
// // ============================================================

// static void captureBaseSampleRateIfNeeded() {

//     if (baseSampleRate != 0) return;

//     AudioInfo info = getPlayerDecoderStream().audioInfo();

//     if (info.sample_rate > 0) {
//         baseSampleRate = info.sample_rate;
//         applySpeed();
//     }
// }

// static void applySpeed() {

//     if (baseSampleRate == 0) return;

//     // Cheap "2x" trick: report a higher sample rate to the output than
//     // the file actually decodes at, so it plays back faster (and higher
//     // pitched). A real time-stretch algorithm would sound better but is
//     // too CPU-heavy for this chip - this is the common low-resource
//     // approach and is good enough for a quick-listen speed button.
//     AudioInfo info = getPlayerDecoderStream().audioInfo();
//     info.sample_rate = baseSampleRate * speedMultiplier;
//     getVolumeOut().setAudioInfo(info);
// }

// static void toggleSpeed() {
//     speedMultiplier = (speedMultiplier == 1) ? 2 : 1;
//     applySpeed();
// }


// // ============================================================
// // ELAPSED / DURATION
// // ============================================================

// static unsigned long getElapsedSeconds() {

//     if (playbackState == STATE_STOPPED) return 0;

//     unsigned long now = (playbackState == STATE_PAUSED) ? pauseStartMillis : millis();
//     unsigned long elapsedMs = now - trackStartMillis - pausedAccumMillis;

//     return (elapsedMs * speedMultiplier) / 1000;
// }

// static unsigned long getEstimatedDurationSeconds() {

//     if (!playerFile) return 0;

//     unsigned long bytesPerSecond = (ASSUMED_BITRATE_KBPS * 1000UL) / 8UL;
//     if (bytesPerSecond == 0) return 0;

//     // Estimated from file size assuming a constant bitrate. True MP3
//     // duration needs the Xing/VBRI header or a full frame scan, which is
//     // more than an on-device progress bar needs.
//     return playerFile.size() / bytesPerSecond;
// }

// static String formatTime(unsigned long totalSeconds) {

//     unsigned long m = totalSeconds / 60;
//     unsigned long s = totalSeconds % 60;

//     String out = String(m) + ":";
//     if (s < 10) out += "0";
//     out += String(s);

//     return out;
// }


// // ============================================================
// // SCROLLING TRACK TITLE
// // ============================================================

// static void resetScrollState() {
//     scrollOffset = 0;
//     lastScrollMillis = millis();
// }

// static void updateScrollState() {
//     if (millis() - lastScrollMillis < SCROLL_INTERVAL_MS) return;
//     lastScrollMillis = millis();
//     scrollOffset++;
// }

// static String getScrolledTrackName() {

//     if (currentTrackIndex < 0) return "";

//     String name = String(trackNames[currentTrackIndex]);

//     int16_t x1, y1;
//     uint16_t w, h;

//     display.setTextSize(1);
//     display.getTextBounds(name, 0, 0, &x1, &y1, &w, &h);

//     if (w <= (uint16_t)(SCREEN_WIDTH - 4)) {
//         return name;
//     }

//     String loop = name + "   /// ";
//     int len = loop.length();
//     int start = scrollOffset % len;

//     String doubled = loop + loop;
//     return doubled.substring(start, start + 20);
// }


// // ============================================================
// // DRAWING
// // ============================================================

// static void drawListWindow(const char list[][NAME_LEN], int count, int cursor) {

//     const int rowHeight = 10;
//     const int startY = 12;

//     int firstVisible = cursor - (LIST_VISIBLE_ROWS / 2);
//     if (firstVisible < 0) firstVisible = 0;
//     if (firstVisible > count - LIST_VISIBLE_ROWS)
//         firstVisible = max(0, count - LIST_VISIBLE_ROWS);

//     for (int row = 0; row < LIST_VISIBLE_ROWS; row++) {

//         int idx = firstVisible + row;
//         if (idx >= count) break;

//         int y = startY + row * rowHeight;

//         if (idx == cursor) {
//             display.fillRect(0, y - 1, SCREEN_WIDTH, rowHeight, SSD1306_WHITE);
//             display.setTextColor(SSD1306_BLACK);
//         } else {
//             display.setTextColor(SSD1306_WHITE);
//         }

//         display.setCursor(2, y);
//         display.print(list[idx]);
//     }

//     display.setTextColor(SSD1306_WHITE);
// }

// static void drawPlaylistMenu() {

//     display.clearDisplay();
//     drawHeader("MUSIC");

//     if (playlistCount == 0) {
//         printCentered("No folders found", 28);
//         printCentered("Add some in /music", 40);
//     } else {
//         drawListWindow(playlistNames, playlistCount, cursorPlaylist);
//     }

//     display.display();
// }

// static void drawTrackMenu() {

//     display.clearDisplay();
//     drawHeader(currentPlaylistIndex >= 0 ? playlistNames[currentPlaylistIndex] : "TRACKS");

//     if (trackCount == 0) {
//         printCentered("No MP3 files here", 30);
//     } else {
//         drawListWindow(trackNames, trackCount, cursorTrack);
//     }

//     display.display();
// }

// static void drawVolumeBar(int x, int y, int w, int h) {

//     display.drawRect(x, y, w, h, SSD1306_WHITE);

//     int fillW = (int)((muted ? 0.0f : volumeLevel) * (w - 2));
//     if (fillW > 0) display.fillRect(x + 1, y + 1, fillW, h - 2, SSD1306_WHITE);
// }

// static void drawNowPlaying() {

//     display.clearDisplay();

//     const char* header = shuffleAllEnabled
//         ? "SHUFFLE ALL"
//         : (currentPlaylistIndex >= 0 ? playlistNames[currentPlaylistIndex] : "NOW PLAYING");

//     drawHeader(header);

//     display.setTextSize(1);
//     display.setCursor(0, 12);
//     display.print(getScrolledTrackName());

//     // Progress bar.
//     const int barX = 2, barY = 26, barW = SCREEN_WIDTH - 4, barH = 6;
//     display.drawRect(barX, barY, barW, barH, SSD1306_WHITE);

//     unsigned long elapsed = getElapsedSeconds();
//     unsigned long total = getEstimatedDurationSeconds();

//     int fillW = 0;
//     if (total > 0) {
//         fillW = (int)((float)elapsed / (float)total * (barW - 2));
//         fillW = constrain(fillW, 0, barW - 2);
//     }
//     if (fillW > 0) display.fillRect(barX + 1, barY + 1, fillW, barH - 2, SSD1306_WHITE);

//     display.setCursor(0, 36);
//     display.print(formatTime(elapsed));

//     display.setCursor(SCREEN_WIDTH - 28, 36);
//     display.print(formatTime(total));

//     // Status row.
//     display.setCursor(0, 50);
//     if (playbackState == STATE_PLAYING) display.print("> PLAY");
//     else if (playbackState == STATE_PAUSED) display.print("|| PAUSE");
//     else display.print("[] STOP");

//     display.setCursor(0, 58);

//     switch (repeatMode) {
//         case REPEAT_ONE: display.print("RPT:1 "); break;
//         case REPEAT_ALL: display.print("RPT:A "); break;
//         default:         display.print("RPT:- "); break;
//     }

//     if (shuffleAllEnabled)   display.print("SHUF:ALL");
//     else if (shuffleEnabled) display.print("SHUF:ON");
//     else                     display.print("SHUF:-");

//     display.setCursor(SCREEN_WIDTH - 20, 50);
//     display.print(speedMultiplier == 2 ? "2x" : "1x");

//     drawVolumeBar(SCREEN_WIDTH - 24, 58, 22, 6);

//     display.display();
// }


// // ============================================================
// // INPUT HANDLING
// // ============================================================

// static void handlePlaylistMenuInput(PlayerAction action) {

//     if (playlistCount == 0 && action != PLAYER_NAV_BACK) return;

//     switch (action) {

//         case PLAYER_NAV_UP:
//             cursorPlaylist = (cursorPlaylist - 1 + playlistCount) % playlistCount;
//             break;

//         case PLAYER_NAV_DOWN:
//             cursorPlaylist = (cursorPlaylist + 1) % playlistCount;
//             break;

//         case PLAYER_NAV_SELECT:
//             loadPlaylist(cursorPlaylist);
//             cursorTrack = 0;
//             currentScreen = SCREEN_TRACK_MENU;
//             break;

//         case PLAYER_SHUFFLE_ALL_TOGGLE:
//             shuffleAllEnabled = true;
//             playRandomAcrossLibrary();
//             if (trackCount > 0) currentScreen = SCREEN_NOW_PLAYING;
//             break;

//         default:
//             break;
//     }
// }

// static void handleTrackMenuInput(PlayerAction action) {

//     switch (action) {

//         case PLAYER_NAV_UP:
//             if (trackCount > 0) cursorTrack = (cursorTrack - 1 + trackCount) % trackCount;
//             break;

//         case PLAYER_NAV_DOWN:
//             if (trackCount > 0) cursorTrack = (cursorTrack + 1) % trackCount;
//             break;

//         case PLAYER_NAV_SELECT:
//             if (trackCount > 0) {
//                 shufflePos = cursorTrack;
//                 startTrack(cursorTrack);
//                 currentScreen = SCREEN_NOW_PLAYING;
//             }
//             break;

//         case PLAYER_NAV_BACK:
//             currentScreen = SCREEN_PLAYLIST_MENU;
//             break;

//         default:
//             break;
//     }
// }

// static void handleNowPlayingInput(PlayerAction action) {

//     switch (action) {

//         case PLAYER_PLAY_PAUSE:
//             if (playbackState == STATE_PLAYING) pausePlayback();
//             else if (playbackState == STATE_PAUSED) resumePlayback();
//             else if (trackCount > 0) startTrack(currentTrackIndex < 0 ? 0 : currentTrackIndex);
//             break;

//         case PLAYER_STOP:
//             stopPlayback();
//             break;

//         case PLAYER_NEXT:
//             playNext();
//             break;

//         case PLAYER_PREV:
//             playPrevious();
//             break;

//         case PLAYER_SEEK_FORWARD:
//             seekBy(10);
//             break;

//         case PLAYER_SEEK_BACKWARD:
//             seekBy(-10);
//             break;

//         case PLAYER_VOLUME_UP:
//             volumeUp();
//             break;

//         case PLAYER_VOLUME_DOWN:
//             volumeDown();
//             break;

//         case PLAYER_MUTE_TOGGLE:
//             toggleMute();
//             break;

//         case PLAYER_SPEED_TOGGLE:
//             toggleSpeed();
//             break;

//         case PLAYER_REPEAT_TOGGLE:
//             repeatMode = (RepeatMode)((repeatMode + 1) % 3);
//             break;

//         case PLAYER_SHUFFLE_TOGGLE:
//             toggleShuffle();
//             break;

//         case PLAYER_SHUFFLE_ALL_TOGGLE:
//             shuffleAllEnabled = !shuffleAllEnabled;
//             break;

//         case PLAYER_NAV_BACK:
//             currentScreen = SCREEN_TRACK_MENU;
//             break;

//         default:
//             break;
//     }
// }


// // ============================================================
// // PUBLIC API
// // ============================================================

// void mp3PlayerInit() {

//     printAudioHeap("before Bluetooth");
//     initAudio();
//     printAudioHeap("after Bluetooth");

//     randomSeed(micros());

//     scanPlaylists();

//     currentScreen = SCREEN_PLAYLIST_MENU;
//     cursorPlaylist = 0;
//     cursorTrack = 0;
//     playbackState = STATE_STOPPED;
// }

// void mp3PlayerEnterMenu() {
//     scanPlaylists();
//     cursorPlaylist = 0;
//     currentScreen = SCREEN_PLAYLIST_MENU;
// }

// void mp3PlayerUpdate() {

//     if (playbackState != STATE_PLAYING) return;

//     captureBaseSampleRateIfNeeded();

//     if (!getPlayerCopier().copy()) {
//         // Reached the end of the current file.
//         playNext();
//     }

//     if (currentScreen == SCREEN_NOW_PLAYING) {
//         updateScrollState();
//     }
// }

// void mp3PlayerDraw() {
//     switch (currentScreen) {
//         case SCREEN_PLAYLIST_MENU: drawPlaylistMenu(); break;
//         case SCREEN_TRACK_MENU:    drawTrackMenu();    break;
//         case SCREEN_NOW_PLAYING:   drawNowPlaying();   break;
//     }
// }

// bool mp3PlayerHandleInput(PlayerAction action) {

//     if (currentScreen == SCREEN_PLAYLIST_MENU &&
//         action == PLAYER_NAV_BACK) {

//         return true; // tell app navigation: exit MP3 player
//     }

//     switch (currentScreen) {
//         case SCREEN_PLAYLIST_MENU:
//             handlePlaylistMenuInput(action);
//             break;

//         case SCREEN_TRACK_MENU:
//             handleTrackMenuInput(action);
//             break;

//         case SCREEN_NOW_PLAYING:
//             handleNowPlayingInput(action);
//             break;
//     }

//     return false;
// }

// bool mp3PlayerIsActive() {
//     return playbackState == STATE_PLAYING;
// }

// void handleMP3Player() {

//     static bool initialized = false;

//     if (!initialized) {
//         mp3PlayerInit();
//         initialized = true;
//     }

//     PlayerAction action;
//     bool hasAction = false;

//     // ========================================================
//     // KEYPAD
//     // ========================================================

//     char key = getKey();

    

//     switch (key) {

//         case 'D':
//             // SELECT in menus, PLAY/PAUSE while playing
//             action = (currentScreen == SCREEN_NOW_PLAYING)
//                    ? PLAYER_PLAY_PAUSE
//                    : PLAYER_NAV_SELECT;
//             hasAction = true;
//             break;

//         case '*':
//             action = PLAYER_NAV_BACK;
//             hasAction = true;
//             break;

//         case '#':
//             action = PLAYER_STOP;
//             hasAction = true;
//             break;

//         case '6':
//             action = PLAYER_NEXT;
//             hasAction = true;
//             break;

//         case '4':
//             action = PLAYER_PREV;
//             hasAction = true;
//             break;

//         case '3':
//             action = PLAYER_SEEK_FORWARD;
//             hasAction = true;
//             break;

//         case '1':
//             action = PLAYER_SEEK_BACKWARD;
//             hasAction = true;
//             break;

//         case 'A':
//             action = PLAYER_VOLUME_UP;
//             hasAction = true;
//             break;

//         case 'C':
//             action = PLAYER_VOLUME_DOWN;
//             hasAction = true;
//             break;

//         case 'B':
//             action = PLAYER_MUTE_TOGGLE;
//             hasAction = true;
//             break;

//         case '5':
//             action = PLAYER_SPEED_TOGGLE;
//             hasAction = true;
//             break;

//         case '0':
//             action = PLAYER_REPEAT_TOGGLE;
//             hasAction = true;
//             break;

//         case '7':
//             action = PLAYER_SHUFFLE_TOGGLE;
//             hasAction = true;
//             break;

//         case '9':
//             action = PLAYER_SHUFFLE_ALL_TOGGLE;
//             hasAction = true;
//             break;

//         case '2':
//             action = PLAYER_NAV_UP;
//             hasAction = true;
//             break;

//         case '8':
//             action = PLAYER_NAV_DOWN;
//             hasAction = true;
//             break;
//     }

//     // ========================================================
//     // JOYSTICK
//     // ========================================================

//     if (!hasAction) {

//         int vertical = joyVertical(180);

//         if (vertical < 0) {
//             action = PLAYER_NAV_UP;
//             hasAction = true;
//         }
//         else if (vertical > 0) {
//             action = PLAYER_NAV_DOWN;
//             hasAction = true;
//         }
//         else {

//             int horizontal = joyHorizontal(550);

//             if (horizontal < 0) {
//                 action = PLAYER_PREV;
//                 hasAction = true;
//             }
//             else if (horizontal > 0) {
//                 action = PLAYER_NEXT;
//                 hasAction = true;
//             }
//         }
//     }

//     // ========================================================
//     // PROCESS INPUT
//     // ========================================================

//     if (hasAction) {
//         if (mp3PlayerHandleInput(action)) {
//             returnHome();
//             return;
//         }
//     }


//     // ========================================================
//     // KEEP AUDIO RUNNING
//     // ========================================================

//     mp3PlayerUpdate();

//     // ========================================================
//     // DRAW CURRENT SCREEN
//     // ========================================================

//     mp3PlayerDraw();
// }