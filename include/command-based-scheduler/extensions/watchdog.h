/**
 * @file watchdog.h
 * @brief Performance monitoring for scheduler loop timing
 *
 * The watchdog times each phase of the scheduler loop to find performance
 * bottlenecks. When a loop is slow (any phase over the phase threshold, 5ms
 * by default, or the whole loop over the scheduler's 20ms loop time), it
 * prints a breakdown of every phase to the terminal.
 *
 * Turn it on once, e.g. in robotInit():
 *
 *     #include "command-based-scheduler/extensions/watchdog.h"
 *
 *     Scheduler::getInstance().setLoopMonitor(&Watchdog::getInstance());
 *     Watchdog::getInstance().setThreshold(10);   // optional: allow 10ms per phase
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
     * @brief Check if the last loop was slow
     * @return True if any phase took longer than the phase threshold (see
     *         setThreshold()), or the whole loop took longer than 20ms
     *
     * The scheduler runs every 20ms (50Hz), so a loop longer than that delays
     * the next one.
     */
    bool hasSlowEpochs() const {
        for (const auto& epoch : m_epochs) {
            if (epoch.duration > m_thresholdMs) {
                return true;
            }
        }
        return getTotalTime() > kLoopTimeMs;
    }

    /**
     * @brief Set how long one phase of the loop may take before it counts as slow
     * @param thresholdMs Longest a single phase may take, in milliseconds (default 5)
     *
     * Raise it if the watchdog reports phases you know are fine (e.g. a
     * subsystem that redraws the brain screen every loop). The whole-loop
     * limit stays at 20ms, the scheduler's loop time.
     *
     *     Watchdog::getInstance().setThreshold(10);
     */
    void setThreshold(uint32_t thresholdMs) {
        m_thresholdMs = thresholdMs;
    }

    /**
     * @brief Get the phase threshold set by setThreshold()
     * @return Longest a single phase may take, in milliseconds
     */
    uint32_t getThreshold() const {
        return m_thresholdMs;
    }

private:
    static constexpr uint32_t kLoopTimeMs = 20;  ///< The scheduler's loop time (ms)

    std::vector<Epoch> m_epochs;    ///< Timing data for each phase
    uint32_t m_startTime = 0;       ///< Loop start time (ms)
    uint32_t m_lastEpochTime = 0;   ///< Previous epoch end time (ms)
    uint32_t m_thresholdMs = 5;     ///< Longest a single phase may take (ms)
};

#endif // WATCHDOG_H_
