#pragma once

#include <algorithm>
#include <cstdint>
#include <string>

namespace h9_idle {
using Ms = std::uint64_t;
constexpr int MaxMinutes = 1440;
constexpr unsigned int Policies[] = {0, 5, 10, 15, 30, 60};
constexpr Ms OneMinute = 60000;
constexpr Ms ExpiryGrace = 60000;
constexpr Ms MaxPollGap = 6500;
constexpr Ms ReconnectWindow = 120000;
inline int valid(unsigned m) { return m <= MaxMinutes ? static_cast<int>(m) : 0; }
inline int custom(const std::wstring& value) {
    if (value.empty() || value.size() > 4) return 0;
    int out = 0;
    for (auto c : value) {
        if (c < L'0' || c > L'9') return 0;
        out = out * 10 + (c - L'0');
    }
    return valid(out);
}

enum class Status : unsigned {
    Off = 0, Waiting, Unavailable, PCHasAudio, MicActive, BluetoothBusy,
    Checking, Counting, ResumeCheck, Sent, NoConfirmation, Firmware, Suspended
};
struct View {
    Status state = Status::Off;
    unsigned seconds = 0;
    unsigned minutes = 0;
    unsigned long long encode() const {
        return (static_cast<Ms>(minutes) << 32) | (static_cast<Ms>(seconds) << 8) | unsigned(state);
    }
    static View decode(Ms word) {
        return {Status(word & 255), unsigned((word >> 8) & 0xffffff), unsigned(word >> 32)};
    }
};
// Saved only on genuine power transitions, never on ordinary program exit.
// No audio samples, device address, application or title.
struct Checkpoint {
    Ms utc = 0, quiet = 0;
    unsigned minutes = 0, format = 1;
    bool usable(Ms now, unsigned requested) const {
        return utc && now >= utc && valid(minutes) && requested == minutes &&
               format == 1 && quiet <= minutes * OneMinute;
    }
};
struct Sample {
    Ms tick, utc, epoch;
    // epoch changes on any audio, BT notification, uncertainty or lost service.
    Status state;
};
struct Countdown {
    unsigned minutes = 0;
    Ms duration = 0, since = 0, credit = 0, last = 0, epoch = 0, started = 0;
    bool running = false, grace = false;
    Checkpoint previous{};
    View view{};
    explicit Countdown(unsigned requested, Ms now, Checkpoint resume = {})
        : minutes(valid(requested)), duration(minutes * OneMinute), started(now), previous(resume) {
        view = {minutes ? Status::Waiting : Status::Off, 0, minutes};
    }
    void reset(Status reason, bool discard = true) {
        running = grace = false;
        since = credit = last = 0;
        if (discard) previous = {};
        view = {minutes ? reason : Status::Off, 0, minutes};
    }
    Ms elapsed(Ms tick) const {
        if (!running || tick < since) return 0;
        return std::min(duration, credit + (tick - since));
    }
    // The first post-resume dual observation must itself be idle. Waiting for
    // USB enumeration and BT reconnection can take several seconds.
    bool observe(Sample s) {
        if (!minutes) return false;
        if (s.tick < started || s.tick - started > ReconnectWindow) previous = {};
        if (s.state != Status::Counting) {
            reset(s.state, running || s.state != Status::Waiting);
            return false;
        }
        if (running && (s.epoch != epoch || s.tick < last || s.tick - last > MaxPollGap))
            reset(Status::Checking);
        if (!running) {
            running = true;
            since = s.tick;
            epoch = s.epoch;
            if (previous.usable(s.utc, minutes)) {
                credit = std::min(duration, previous.quiet + std::min(duration, s.utc - previous.utc));
                grace = (credit == duration);
            }
            previous = {};
        }
        last = s.tick;
        Ms left = duration - elapsed(s.tick);
        if (grace && s.tick - since < ExpiryGrace) left = std::max(left, ExpiryGrace - (s.tick - since));
        view = {grace ? Status::ResumeCheck : Status::Counting, unsigned((left + 999) / 1000), minutes};
        return left == 0;
    }
    // The only path to send also needs a new successful full device check.
    bool confirmed(Sample s) {
        return running && s.tick > last && observe(s);
    }
};
} // namespace h9_idle
