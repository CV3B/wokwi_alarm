#include <iostream>
#include <cstdlib>
#include <cstddef>

#include "AlarmController.hpp"

int main() {
    AlarmController controller;
    {    
        if (controller.update(Reading{800}) != UpdateResult::ok || !controller.alarm()) {
            std::cerr << "FAIL ReadingShouldTurnOnAlarm: 800 should turn the alarm on\n";
            return EXIT_FAILURE;
        }
    }

    {    
        int const arrayLength = 4;
        uint16_t readings[arrayLength] = {749, 750, 799, 800};
        bool expectedAnswers[arrayLength] = {false, false, false, true};
        for (size_t i = 0; i < arrayLength; i++)
        {
            if (controller.update(Reading{readings[i]}) != UpdateResult::ok || controller.alarm() != expectedAnswers[i]) {
                std::cerr << "FAIL ActiveAlarmOffRisingValues: " << readings[i] << " should turn the alarm " << (expectedAnswers[i] ? "on" : "off") << "\n";
                return EXIT_FAILURE;
            }
        }
    }

    {    
        int const arrayLength = 3;
        uint16_t readings[arrayLength] = {799, 751, 750};
        bool expectedAnswers[arrayLength] = {true, true, false};
        for (size_t i = 0; i < arrayLength; i++)
        {
            if (controller.update(Reading{readings[i]}) != UpdateResult::ok || controller.alarm() != expectedAnswers[i]) {
                std::cerr << "FAIL FallingValuesHysteresis: " << readings[i] << " should turn the alarm " << (expectedAnswers[i] ? "on" : "off") << "\n";
                return EXIT_FAILURE;
            }
        }
    }

    if (controller.update(Reading{0}) != UpdateResult::ok || controller.update(Reading{1023}) != UpdateResult::ok || !controller.alarm()) {
        std::cerr << "FAIL AllowedBoundaries0And1023AndInvalidBoundary: 0 or 1023 should be valid\n";
        return EXIT_FAILURE;
    }
    uint8_t statusBefore = controller.status();
    if (controller.update(Reading{1024}) != UpdateResult::invalid || controller.status() != statusBefore) {
        std::cerr << "FAIL AllowedBoundaries0And1023AndInvalidBoundary: 1024 should leave active and alarm the same as before and be invalid\n";
        return EXIT_FAILURE;
    }
    
    controller.set_active(false);
    if (controller.update(Reading{1023}) != UpdateResult::ok || controller.status() != 0) {
        std::cerr << "FAIL DeactivationAndReactivation: 1023 should have the status not active\n";
        return EXIT_FAILURE;
    }
    controller.set_active(true);
    if (controller.update(Reading{1023}) != UpdateResult::ok || controller.status() != (controller.activeMask | controller.alarmMask)) {
        std::cerr << "FAIL DeactivationAndReactivation: 1023 should have the status active and alarm active\n";
        return EXIT_FAILURE;
    }

    {    
        Reading readingOne{1};
        Reading readingTwo{1};
        if (readingOne != readingTwo || !(readingOne == readingTwo)) {
            std::cerr << "FAIL ReadingOperatorEquals: the two readings should equal each other\n";
            return EXIT_FAILURE;
        }
    }

    {    
        Reading readingOne{1};
        Reading readingTwo{2};
        if (readingOne == readingTwo || !(readingTwo != readingOne)) {
            std::cerr << "FAIL ReadingOperatorNotEquals: the two readings should not equal each other\n";
            return EXIT_FAILURE;
        }
    }

    return EXIT_SUCCESS;
}
