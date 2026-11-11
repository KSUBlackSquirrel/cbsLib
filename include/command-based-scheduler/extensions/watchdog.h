/**
 * @file watchdog.h
 * @brief Performance monitoring for scheduler loop timing
 *
 * The watchdog times each phase of the scheduler loop to find performance
 * bottlenecks. When a loop is slow (any phase over 5ms, or the whole loop
 * over 20ms), it prints a breakdown of every phase to the terminal.
 *
 * Turn it on once, e.g. in robotInit():
 *
 *     #include "command-based-scheduler/extensions/watchdog.h"
 *
 *     Scheduler::getInstance().setLoopMonitor(&Watchdog::getInstance());
 */
#ifndef WATCHDOG_H_
#define WATCHDOG_H_

#include "command-based-scheduler/scheduler.h"
#include "pros/rtos.hpp"
#include <cstdio>
#include <vector>
#include <string>

/**
 * @brief LoopMonitor that reports slow scheduler loops to the terminal
 */
class Watchdog : public LoopMonitor {
public:
    Watchdog() {}

    /**
     * @brief Get the singleton watchdog instance
     * @return Reference to global watchdog
     */
    static Watchdog& getInstance() {
        static Watchdog instance;
        return instance;
    }

    /**
     * @brief Timing information for one phase of scheduler loop
     */
    struct Epoch {
        std::string name;   ///< Name of the phase ("controllers.poll()", etc.)
        uint32_t timestamp; ///< Time since loop start (ms)
        uint32_t duration;  ///< Duration of this phase (ms)
    };

    /**
     * @brief Clear the previous loop's timing and capture the start time
     */
    void beginLoop() override {
        m_epochs.clear();
        uint32_t now = pros::millis();
        m_startTime = now;
        m_lastEpochTime = now;
    }

    /**
     * @brief Record how long the phase that just finished took
     * @param name Name of the phase
     */
    void phaseDone(const char* name) override {
        uint32_t currentTime = pros::millis();

        Epoch epoch;
        epoch.name = name;
        epoch.timestamp = currentTime - m_startTime;
        epoch.duration = currentTime - m_lastEpochTime;

        m_epochs.push_back(epoch);
        m_lastEpochTime = currentTime;
    }

    /**
     * @brief Print the phase breakdown if this loop was slow
     */
    void endLoop() override {
        if (hasSlowEpochs()) {
            printf("[WATCHDOG] WARNING: Slow loop detected!\n");
            printEpochs();
        }
    }

    /**
     * @brief Print performance summary showing all phase timings
     *
     * Output includes each phase name and duration, plus total loop time.
     */
    void printEpochs() const {
        printf("[WATCHDOG] Performance Summary:\n");
        for (const auto& epoch : m_epochs) {
            printf("  %s: %ldms\n", epoch.name.c_str(), static_cast<long>(epoch.duration));
        }
        printf("  Total Loop: %ldms\n", static_cast<long>(getTotalTime()));
    }

    /**
     * @brief Get total time for current scheduler loop
     * @return Total loop time in milliseconds
     */
    uint32_t getTotalTime() const {
        if (m_epochs.empty()) return 0;
        return m_epochs.back().timestamp + m_epochs.back().duration;
    }

    /**
     * @brief Check if any phase exceeded threshold or total loop is slow
     * @param thresholdMs Threshold for individual phases (default 5ms)
     * @return True if any phase is slow or total loop exceeds 20ms
     *
     * Scheduler loops should complete in ~20ms for 50Hz operation.
     */
    bool hasSlowEpochs(uint32_t thresholdMs = 5) const {
        for (const auto& epoch : m_epochs) {
            if (epoch.duration > thresholdMs) {
                return true;
            }
        }
        return getTotalTime() > 20;
    }

private:
    std::vector<Epoch> m_epochs;    ///< Timing data for each phase
    uint32_t m_startTime = 0;       ///< Loop start time (ms)
    uint32_t m_lastEpochTime = 0;   ///< Previous epoch end time (ms)
};

#endif // WATCHDOG_H_
