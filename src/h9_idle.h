#pragma once
#include "h9_idle_model.h"
#include "h9_manual.h"

namespace h9_idle {
// UI-thread entry points. No device access when disabled or in demo mode.
void configure(unsigned minutes, bool startup = false);
void suspend(bool shuttingDown);
void confirmedShutdown();
void resume();
void close();
View status();
// UI thread only. Begins one bounded request, without changing timer preferences.
bool powerOffNow();
Manual manualStatus();
} // namespace h9_idle
