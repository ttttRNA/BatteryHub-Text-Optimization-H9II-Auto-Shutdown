#pragma once
#include "h9_idle_model.h"

// One explicit dashboard gesture, never a scheduled or retried operation.
// This path deliberately has no Bluetooth, playback or idle-time condition.
namespace h9_idle {
enum class Manual : unsigned { Ready, Checking, Sent, Unconfirmed, NoLink, Firmware, Unavailable, Recent };
constexpr Ms ManualDeadline = 2400;
constexpr Ms ManualCooldown = 6000;

inline bool manualFresh(Ms started, Ms now, bool cancelled, bool ending) {
    return !cancelled && !ending && now >= started && now - started <= ManualDeadline;
}
inline bool manualRecent(Ms sent, Ms now) {
    return sent && (now < sent || now - sent < ManualCooldown);
}

// A new link, a failed read or an update notification invalidates authorization.
// The caller owns the receiver and checks both HID handles once more at commit.
template<class Transport, class Fresh, class Commit>
Manual checkManual(Transport& link, Fresh fresh, Commit commit) {
    if (!fresh() || !link.query(0)) return Manual::Unavailable;
    if (link.rf != 1) return Manual::NoLink;
    if (!fresh() || !link.query(1)) return Manual::Unavailable;
    if (link.ota != 0) return Manual::Firmware;
    if (!fresh() || !link.query(2)) return Manual::Unavailable;
    if (!link.fw) return Manual::Firmware;
    if (!link.drain() || !fresh()) return Manual::Unavailable;
    if (link.rf != 1) return Manual::NoLink;
    if (link.ota != 0 || !link.fw) return Manual::Firmware;
    return commit();
}
} // namespace h9_idle
