#pragma once

#include "canvas.h"

namespace OfficialEpd {

bool begin();
bool flush(Canvas &canvas);
bool isReady();

}  // namespace OfficialEpd
