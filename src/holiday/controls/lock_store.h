#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include "lock_state.h"

// Reads and writes the lock record in the ESP32's NVS flash. Firmware only.
// Writes happen on lock/unlock presses, never in the animation loop, and are skipped when
// nothing changed, so flash wear is negligible.

class LockStore {
public:
    // Load and validate. On any problem (first boot, missing, truncated, corrupt, unknown
    // version, out-of-range) returns unlocked and rewrites a clean unlocked record.
    lockstate::State load(uint8_t animCount) {
        lockstate::State s = {};
        uint8_t buf[lockstate::RECORD_SIZE];
        size_t len = 0;

        if (prefs.begin(NS, true)) {                       // read-only
            len = prefs.getBytesLength(KEY);
            if (len == lockstate::RECORD_SIZE) prefs.getBytes(KEY, buf, len);
            prefs.end();
        }

        lockstate::State parsed;
        lockstate::Result r = (len == 0) ? lockstate::Result::BAD_SIZE
                                         : lockstate::decode(buf, len, animCount, parsed);
        if (r == lockstate::Result::OK) {
            s = parsed;
            last = s;
            haveLast = true;
        } else {
            Serial.printf("Lock state %s (%s): unlocked, normal cycling\n",
                          len == 0 ? "not stored" : "invalid", lockstate::describe(r));
            save(s);                                       // heal with a valid unlocked record
        }
        return s;
    }

    void save(const lockstate::State& s) {
        if (haveLast && lockstate::same(last, s)) return;
        uint8_t buf[lockstate::RECORD_SIZE];
        lockstate::encode(s, buf);
        bool ok = false;
        if (prefs.begin(NS, false)) {
            ok = prefs.putBytes(KEY, buf, sizeof(buf)) == sizeof(buf);
            prefs.end();
        }
        if (ok) { last = s; haveLast = true; }
        else    Serial.println("WARNING: could not save the lock state");
    }

private:
    static constexpr const char* NS = "holiday";
    static constexpr const char* KEY = "lock";
    Preferences prefs;
    lockstate::State last = {};
    bool haveLast = false;
};
