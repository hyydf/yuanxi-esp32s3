#include "media_store.h"

#include <ArduinoJson.h>
#include <Preferences.h>
#include <string.h>

namespace MediaStore {
namespace {

constexpr uint32_t kMagic = 0x4D454431UL;  // "MED1"
constexpr uint16_t kVersion = 1;
constexpr char kNamespace[] = "yuanxi_media";
constexpr char kLegacyNamespace[] = {
    'n', 'e', 't', 's', 'c', 'o', 'p', 'e', '_', 'm', 'e', 'd', 'i', 'a', '\0'};
constexpr uint16_t kLyricsPerPage = 20;

MediaState state = {};
SemaphoreHandle_t stateMutex = nullptr;

void copyText(char *dst, size_t size, const char *src) {
  if (!dst || size == 0) return;
  if (!src) src = "";
  size_t length = strlen(src);
  if (length >= size) length = size - 1;
  memcpy(dst, src, length);
  dst[length] = '\0';
}

void loadDefaults() {
  memset(&state, 0, sizeof(state));
  state.magic = kMagic;
  state.version = kVersion;
  copyText(state.title, sizeof(state.title), "尚未推送歌曲");
  copyText(state.artist, sizeof(state.artist), "请在网页音乐页选择歌曲");
  copyText(state.lyrics, sizeof(state.lyrics), "歌词会显示在这里\n选择歌曲并获取歌词后\n点击“推送到墨水屏”");
}

void saveLocked() {
  state.magic = kMagic;
  state.version = kVersion;
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return;
  prefs.putBytes("state", &state, sizeof(state));
  prefs.end();
}

uint16_t lyricLineCountLocked(const MediaState &media) {
  uint16_t lines = media.lyrics[0] ? 1 : 0;
  for (size_t i = 0; media.lyrics[i]; ++i) {
    if (media.lyrics[i] == '\n' && media.lyrics[i + 1]) ++lines;
  }
  return lines;
}

uint16_t lyricPageCountLocked(const MediaState &media) {
  const uint16_t lines = lyricLineCountLocked(media);
  return lines
             ? static_cast<uint16_t>((lines + kLyricsPerPage - 1) / kLyricsPerPage)
             : 1;
}

uint16_t normalizePageLocked(uint16_t page) {
  const uint16_t pages = lyricPageCountLocked(state);
  if (page >= pages) page = pages ? static_cast<uint16_t>(pages - 1) : 0;
  return page;
}

}  // namespace

void begin() {
  stateMutex = xSemaphoreCreateMutex();
  loadDefaults();
  auto loadFrom = [&](const char *namespaceName) {
    Preferences prefs;
    if (!prefs.begin(namespaceName, true)) return false;
    bool valid = false;
    const size_t stored = prefs.getBytesLength("state");
    if (stored == sizeof(state)) {
      MediaState loaded = {};
      if (prefs.getBytes("state", &loaded, sizeof(loaded)) == sizeof(loaded) &&
          loaded.magic == kMagic && loaded.version == kVersion) {
        loaded.title[sizeof(loaded.title) - 1] = '\0';
        loaded.artist[sizeof(loaded.artist) - 1] = '\0';
        loaded.lyrics[sizeof(loaded.lyrics) - 1] = '\0';
        state = loaded;
        state.lyricPage = normalizePageLocked(state.lyricPage);
        valid = true;
      }
    }
    prefs.end();
    return valid;
  };
  const bool loaded = loadFrom(kNamespace);
  const bool migrated = !loaded && loadFrom(kLegacyNamespace);
  if (migrated) saveLocked();
}

bool snapshot(MediaState &out) {
  if (!stateMutex ||
      xSemaphoreTake(stateMutex, pdMS_TO_TICKS(1000)) != pdTRUE)
    return false;
  out = state;
  xSemaphoreGive(stateMutex);
  return true;
}

bool summary(MediaSummary &out) {
  if (!stateMutex ||
      xSemaphoreTake(stateMutex, pdMS_TO_TICKS(500)) != pdTRUE)
    return false;
  out.lyricPage = state.lyricPage;
  out.lyricPages = lyricPageCountLocked(state);
  copyText(out.title, sizeof(out.title), state.title);
  copyText(out.artist, sizeof(out.artist), state.artist);
  xSemaphoreGive(stateMutex);
  return true;
}

bool set(const char *title, const char *artist, const char *lyrics,
         bool clearPage, int requestedPage) {
  if (!title || !lyrics) return false;
  if (strlen(title) >= sizeof(state.title) || strlen(artist ? artist : "") >= sizeof(state.artist) ||
      strlen(lyrics) >= sizeof(state.lyrics)) {
    return false;
  }
  if (!stateMutex ||
      xSemaphoreTake(stateMutex, pdMS_TO_TICKS(1000)) != pdTRUE)
    return false;
  copyText(state.title, sizeof(state.title), title);
  copyText(state.artist, sizeof(state.artist), artist);
  copyText(state.lyrics, sizeof(state.lyrics), lyrics);
  if (requestedPage >= 0) {
    state.lyricPage = normalizePageLocked(
        requestedPage > UINT16_MAX ? UINT16_MAX
                                   : static_cast<uint16_t>(requestedPage));
  } else if (clearPage) {
    state.lyricPage = 0;
  } else {
    state.lyricPage = normalizePageLocked(state.lyricPage);
  }
  saveLocked();
  xSemaphoreGive(stateMutex);
  return true;
}

bool setLyricPage(uint16_t page) {
  if (!stateMutex ||
      xSemaphoreTake(stateMutex, pdMS_TO_TICKS(1000)) != pdTRUE)
    return false;
  state.lyricPage = normalizePageLocked(page);
  xSemaphoreGive(stateMutex);
  return true;
}

bool stepLyricPage(int delta, uint16_t &newPage, uint16_t &pages,
                   bool &changed) {
  if (!stateMutex ||
      xSemaphoreTake(stateMutex, pdMS_TO_TICKS(1000)) != pdTRUE)
    return false;
  pages = lyricPageCountLocked(state);
  uint16_t target = state.lyricPage;
  if (delta < 0) {
    const uint16_t amount = static_cast<uint16_t>(-delta);
    target = amount > target ? 0 : static_cast<uint16_t>(target - amount);
  } else if (delta > 0) {
    const uint32_t requested =
        static_cast<uint32_t>(target) + static_cast<uint32_t>(delta);
    const uint16_t last = pages ? static_cast<uint16_t>(pages - 1) : 0;
    target = requested > last ? last : static_cast<uint16_t>(requested);
  }
  changed = target != state.lyricPage;
  state.lyricPage = target;
  newPage = state.lyricPage;
  xSemaphoreGive(stateMutex);
  return true;
}

bool clear() {
  if (!stateMutex ||
      xSemaphoreTake(stateMutex, pdMS_TO_TICKS(1000)) != pdTRUE)
    return false;
  loadDefaults();
  saveLocked();
  xSemaphoreGive(stateMutex);
  return true;
}

uint16_t lyricLineCount(const MediaState &media) {
  return lyricLineCountLocked(media);
}

uint16_t lyricPageCount(const MediaState &media) {
  return lyricPageCountLocked(media);
}

const char *lyricPageStart(const MediaState &media, uint16_t page) {
  const uint16_t pages = lyricPageCountLocked(media);
  if (page >= pages) page = pages ? static_cast<uint16_t>(pages - 1) : 0;
  if (page == 0) return media.lyrics;
  uint16_t line = 0;
  const char *p = media.lyrics;
  while (*p && line < page * kLyricsPerPage) {
    if (*p == '\n') ++line;
    ++p;
  }
  return p;
}

String stateJson(bool includeLyrics) {
  MediaState *copy = static_cast<MediaState *>(ps_malloc(sizeof(MediaState)));
  if (!copy) return F("{\"error\":\"media memory\"}");
  if (!snapshot(*copy)) {
    free(copy);
    return F("{\"error\":\"media busy\"}");
  }
  JsonDocument doc;
  doc["title"] = copy->title;
  doc["artist"] = copy->artist;
  doc["lyricPage"] = copy->lyricPage;
  doc["lyricPages"] = lyricPageCountLocked(*copy);
  doc["lyricLines"] = lyricLineCountLocked(*copy);
  if (includeLyrics) doc["lyrics"] = copy->lyrics;
  String out;
  out.reserve(includeLyrics ? 4500 : 384);
  serializeJson(doc, out);
  free(copy);
  return out;
}

}  // namespace MediaStore
