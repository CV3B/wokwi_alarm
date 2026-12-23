#ifndef COURSE_ALARM_CONTROLLER_HPP
#define COURSE_ALARM_CONTROLLER_HPP

#include <stdint.h>

#include "Reading.hpp"

enum class UpdateResult { ok, invalid };

class AlarmController {
public:
    static constexpr uint8_t activeMask = 1U << 0;
    static constexpr uint8_t alarmMask = 1U << 1;

    UpdateResult update(Reading reading) {
        if (reading.raw > 1023) {
            return UpdateResult::invalid;
        }

        if ((status_ & activeMask) == 0) {
            return UpdateResult::ok;
        }

        if (reading.raw >= 800) {
            status_ |= alarmMask;
        }

        if (reading.raw <= 750) {
            status_ &= ~alarmMask;
        }

        return UpdateResult::ok;
    }

    void set_active(bool enabled) {
        if (enabled) {
            status_ |= activeMask;
        }
        else {
            status_ &= ~(alarmMask | activeMask);
        }
    }

    uint8_t status() const {
        return status_;
    }

    bool alarm() const {
        return status_ & alarmMask;
    }

private:
    uint8_t status_{1}; // Start: aktiv, larm av.

};

#endif
