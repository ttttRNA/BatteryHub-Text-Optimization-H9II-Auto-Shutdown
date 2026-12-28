#pragma once
#include "h9_idle_model.h"
#include "h9_manual.h"
#include <cstdint>

namespace h9_idle {
// UI-thread entry points. No device access when disabled or in demo mode.
void configure(unsigned minutes, bool startup = false);
void suspend(bool shuttingDown);
void prepareEnd(bool enabled,std::intptr_t flags);
void finishEnd(bool enabled,bool committed,std::intptr_t flags);
void receiverChangedDuringEnd();
void resume();
void close();
View status();
// UI thread only. Begins one bounded request, without changing timer preferences.
bool powerOffNow();
Manual manualStatus();
} // namespace h9_idle
