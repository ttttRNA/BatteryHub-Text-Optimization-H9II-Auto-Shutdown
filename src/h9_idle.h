#pragma once
#include "h9_idle_model.h"

namespace h9_idle {
// UI-thread entry points. No device access when disabled or in demo mode.
void configure(unsigned minutes, bool startup = false);
void suspend(bool shuttingDown);
void confirmedShutdown();
void resume();
void close();
View status();
} // namespace h9_idle
