#include "buttons.h"

namespace Buttons {
namespace {

constexpr uint8_t kPins[static_cast<uint8_t>(Key::kCount)] = {
    0,   // BOOT - previous feature group
    9,   // next feature group
    46,  // previous page inside the group
    3,   // next page inside the group
};

bool activeLow[static_cast<uint8_t>(Key::kCount)] = {
    true, false, false, false,
};

constexpr uint32_t kDebounceMs = 50;
constexpr uint32_t kTapCooldownMs = 350;

struct KeyState {
  bool stable;
  bool raw;
  uint32_t changedAt;
};

KeyState keys[static_cast<uint8_t>(Key::kCount)] = {};

// Events are queued by poll() so a press is never lost between UI redraws.
constexpr uint8_t kQueueSize = 8;
Event queue[kQueueSize];
Key queueKey[kQueueSize];
uint8_t queueHead = 0;
uint8_t queueTail = 0;
uint32_t lastPushAt[static_cast<uint8_t>(Key::kCount)] = {};
Diagnostics diag = {0, 0, 0, 0, 0xFF, 0, 0, 0};

bool push(Event ev, Key key) {
  const uint8_t keyIndex = static_cast<uint8_t>(key);
  const uint32_t now = millis();
  if (keyIndex < static_cast<uint8_t>(Key::kCount) &&
      now - lastPushAt[keyIndex] < kTapCooldownMs) {
    ++diag.droppedEvents;
    return false;
  }
  const uint8_t next = static_cast<uint8_t>((queueHead + 1) % kQueueSize);
  if (next == queueTail) {
    ++diag.droppedEvents;
    return false;  // full: drop the newest to keep the order
  }
  if (keyIndex < static_cast<uint8_t>(Key::kCount))
    lastPushAt[keyIndex] = now;
  queue[queueHead] = ev;
  queueKey[queueHead] = key;
  queueHead = next;
  diag.queuedEvents++;
  diag.lastQueuedAt = now;
  diag.lastQueuedKey = keyIndex;
  return true;
}

}  // namespace

void begin() {
  for (uint8_t i = 0; i < static_cast<uint8_t>(Key::kCount); ++i) {
    // Probe with a pull-up. A board with an external 10k pull-down remains
    // low (active-high switch); a board that switches to GND remains high.
    pinMode(kPins[i], INPUT_PULLUP);
  }
  delay(20);
  uint8_t activeLowMask = 0;
  for (uint8_t i = 0; i < static_cast<uint8_t>(Key::kCount); ++i) {
    // Factory and clone boards exist with both polarities. The released state
    // is the opposite of the pressed state, so detect it once at boot.
    activeLow[i] = digitalRead(kPins[i]) == HIGH;
    if (activeLow[i]) activeLowMask |= static_cast<uint8_t>(1u << i);
    if (i > 0)
      pinMode(kPins[i], activeLow[i] ? INPUT_PULLUP : INPUT_PULLDOWN);
    keys[i] = {false, false, millis()};
  }
  queueHead = queueTail = 0;
  diag = {0, 0, 0, 0, 0xFF, 0, activeLowMask, 0};
  for (uint8_t i = 0; i < static_cast<uint8_t>(Key::kCount); ++i)
    lastPushAt[i] = millis() - kTapCooldownMs;
  Serial.printf("[btn] BOOT=GPIO%d(group-prev) IO%d(group-next) "
                "IO%d(page-prev) IO%d(page-next), active-low mask=0x%02X\n",
                kPins[0], kPins[1], kPins[2], kPins[3],
                activeLowMask);
}

Event poll(Key &key) {
  const uint32_t now = millis();
  uint8_t pinMask = 0;

  for (uint8_t i = 0; i < static_cast<uint8_t>(Key::kCount); ++i) {
    const bool pinHigh = digitalRead(kPins[i]) == HIGH;
    if (pinHigh) pinMask |= static_cast<uint8_t>(1u << i);
    const bool level = activeLow[i] ? !pinHigh : pinHigh;
    KeyState &st = keys[i];

    if (level != st.raw) {
      st.raw = level;
      st.changedAt = now;
      continue;
    }
    if (now - st.changedAt < kDebounceMs) continue;

    if (level != st.stable) {
      st.stable = level;
      static const char *const names[] = {"BOOT/0", "IO9", "IO46", "IO3"};
      Serial.printf("[btn] %s %s\n", names[i], level ? "DOWN" : "UP");
      // Emit once after the press is stable. Waiting for release made long
      // holds fall into the old long-press path, where navigation did nothing.
      // Holding a key must remain one action, so release never emits again.
      if (level) {
        ++diag.stablePresses;
        push(Event::kPress, static_cast<Key>(i));
      }
    }
  }
  diag.pinMask = pinMask;
  diag.queueDepth = static_cast<uint8_t>(
      (queueHead + kQueueSize - queueTail) % kQueueSize);

  if (queueTail == queueHead) {
    key = Key::kGroupPrev;
    return Event::kNone;
  }
  key = queueKey[queueTail];
  const Event ev = queue[queueTail];
  queueTail = static_cast<uint8_t>((queueTail + 1) % kQueueSize);
  return ev;
}

bool isDown(Key key) {
  const uint8_t i = static_cast<uint8_t>(key);
  if (i >= static_cast<uint8_t>(Key::kCount)) return false;
  return keys[i].stable;
}

uint8_t pressedMask() {
  uint8_t mask = 0;
  for (uint8_t i = 0; i < static_cast<uint8_t>(Key::kCount); ++i) {
    if (keys[i].stable) mask |= static_cast<uint8_t>(1u << i);
  }
  return mask;
}

Diagnostics diagnostics() { return diag; }

}  // namespace Buttons
