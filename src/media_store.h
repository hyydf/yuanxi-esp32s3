#pragma once

#include <Arduino.h>
#include <stddef.h>

struct MediaState {
  uint32_t magic;
  uint16_t version;
  uint16_t lyricPage;
  char title[96];
  char artist[96];
  char lyrics[4097];
};

struct MediaSummary {
  uint16_t lyricPage;
  uint16_t lyricPages;
  char title[96];
  char artist[96];
};

namespace MediaStore {

void begin();
bool snapshot(MediaState &out);
bool summary(MediaSummary &out);

bool set(const char *title, const char *artist, const char *lyrics,
         bool clearPage, int requestedPage = -1);
bool setLyricPage(uint16_t page);
bool stepLyricPage(int delta, uint16_t &newPage, uint16_t &pages,
                   bool &changed);
bool clear();

uint16_t lyricPageCount(const MediaState &media);
uint16_t lyricLineCount(const MediaState &media);
const char *lyricPageStart(const MediaState &media, uint16_t page);

String stateJson(bool includeLyrics);

}  // namespace MediaStore
