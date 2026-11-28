#pragma once

#include <Arduino.h>

// Physical buttons on the 4.2" hardware platform.
//
// Physical order from top to bottom:
//   GPIO0  BOOT   previous feature group
//   GPIO9         next feature group
//   GPIO46        previous page inside the feature group / previous lyric page
//   GPIO3         next page inside the feature group / next lyric page
// GPIO0 is active-LOW through the BOOT strap pull-up. The other three keys are
// active-HIGH with external pull-downs.
namespace Buttons {

enum class Key : uint8_t {
  kGroupPrev = 0,
  kGroupNext,
  kPagePrev,
  kPageNext,
  kCount
};

enum class Event : uint8_t { kNone = 0, kPress };

struct Diagnostics {
  uint32_t stablePresses;
  uint32_t queuedEvents;
  uint32_t droppedEvents;
  uint32_t lastQueuedAt;
  uint8_t lastQueuedKey;
  uint8_t pinMask;
  uint8_t activeLowMask;
  uint8_t queueDepth;
};

void begin();

// Polls the keys and returns the most recent event, one per call.
Event poll(Key &key);

bool isDown(Key key);
uint8_t pressedMask();
Diagnostics diagnostics();

}  // namespace Buttons
