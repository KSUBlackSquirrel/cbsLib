/**
 * @file scheduler_tests.cpp
 * @brief Behavior tests for the Command-Based Scheduler library
 *
 * Built and run by tests/test_scheduler.py. Each TEST runs in its own process.
 * Tests named aborts* pass when the program aborts with a FATAL message.
 */
#include "hosttest.h"
#include "command-based-scheduler/api.h"
#include "command-based-scheduler/extensions/watchdog.h"

#include <memory>
#include <string>
#include <vector>

// ============================================================================
// Helpers
// ============================================================================

static Scheduler& scheduler() { return Scheduler::getInstance(); }

/// Start the scheduler with the robot enabled, as initialize() + opcontrol() do
static void start() {
    scheduler().begin();
    scheduler().setRobotEnabled(true);
}

/// Lifecycle calls made by every copy of a CountingCommand
struct Counts {
    int initialize = 0;
    int execute = 0;
    int finished = 0;
    int interrupted = 0;
    int ended() const { return finished + interrupted; }
};

class TestSubsystem : public SubsystemBase {
public:
    int periodicCalls = 0;
    void periodic() override { ++periodicCalls; }
};

/// Records its lifecycle into a shared Counts; finishes after `runFor` executes (-1 = never)
class CountingCommand : public CommandHelper<CountingCommand> {
public:
    explicit CountingCommand(Counts* counts, SubsystemBase* subsystem = nullptr, int runFor = -1)
        : m_counts(counts), m_runFor(runFor) {
        if (subsystem) addRequirements(subsystem);
    }
    void initialize() override { ++m_counts->initialize; m_executed = 0; }
    void execute() override { ++m_counts->execute; ++m_executed; }
    void end(bool interrupted) override { ++(interrupted ? m_counts->interrupted : m_counts->finished); }
    bool isFinished() override { return m_runFor >= 0 && m_executed >= m_runFor; }

    int executed() const { return m_executed; }

private:
    Counts* m_counts;
    int m_runFor;
    int m_executed = 0;
};

// ============================================================================
// Scheduling and lifecycle
// ============================================================================

TEST(scheduleInitializesOnce) {
    start();
    Counts counts;
    CountingCommand cmd(&counts);
    scheduler().schedule(&cmd);
    EXPECT(counts.initialize == 1);
    EXPECT(counts.execute == 0);
    scheduler().run();
    scheduler().run();
    EXPECT(counts.initialize == 1);
    EXPECT(counts.execute == 2);
}

TEST(finishedCommandEndsAndIsRemoved) {
    start();
    Counts counts;
    CountingCommand cmd(&counts, nullptr, 2);
    scheduler().schedule(&cmd);
    scheduler().run();
    EXPECT(scheduler().isScheduled(&cmd));
    scheduler().run();
    EXPECT(counts.finished == 1);
    EXPECT(counts.interrupted == 0);
    EXPECT(!scheduler().isScheduled(&cmd));
    EXPECT(scheduler().empty());
}

TEST(cancelInterruptsCommand) {
    start();
    Counts counts;
    CountingCommand cmd(&counts);
    CommandBase* running = scheduler().schedule(&cmd);
    scheduler().run();
    scheduler().cancel(running);
    EXPECT(counts.interrupted == 1);
    EXPECT(counts.finished == 0);
    EXPECT(scheduler().empty());
}

TEST(schedulingRunningCommandAgainReturnsSameInstance) {
    start();
    Counts counts;
    CountingCommand cmd(&counts);
    CommandBase* first = scheduler().schedule(&cmd);
    CommandBase* second = scheduler().schedule(&cmd);
    EXPECT(first == second);
    EXPECT(counts.initialize == 1);
    EXPECT(scheduler().size() == 1);
}

TEST(scheduledCommandIsACopy) {
    start();
    Counts counts;
    CountingCommand cmd(&counts);
    CommandBase* running = scheduler().schedule(&cmd);
    scheduler().run();
    EXPECT(running != &cmd);
    EXPECT(static_cast<CountingCommand*>(running)->executed() == 1);
    EXPECT(cmd.executed() == 0);
}

TEST(commandCanBeScheduledAgainAfterItEnds) {
    start();
    Counts counts;
    CountingCommand cmd(&counts, nullptr, 1);
    scheduler().schedule(&cmd);
    scheduler().run();
    EXPECT(scheduler().empty());
    scheduler().schedule(&cmd);
    EXPECT(counts.initialize == 2);
}

TEST(cancelAllInterruptsEveryCommand) {
    start();
    Counts a, b;
    CountingCommand cmdA(&a), cmdB(&b);
    scheduler().schedule(&cmdA);
    scheduler().schedule(&cmdB);
    scheduler().cancelAll();
    EXPECT(a.interrupted == 1);
    EXPECT(b.interrupted == 1);
    EXPECT(scheduler().empty());
}

TEST(schedulingNullIsIgnored) {
    start();
    EXPECT(scheduler().schedule(nullptr) == nullptr);
    EXPECT(scheduler().empty());
}

// ============================================================================
// Requirements
// ============================================================================

TEST(newCommandInterruptsCommandUsingSameSubsystem) {
    start();
    TestSubsystem sub;
    Counts a, b;
    CountingCommand cmdA(&a, &sub), cmdB(&b, &sub);
    scheduler().schedule(&cmdA);
    CommandBase* runningB = scheduler().schedule(&cmdB);
    EXPECT(a.interrupted == 1);
    EXPECT(b.initialize == 1);
    EXPECT(scheduler().requiring(&sub) == runningB);
    EXPECT(sub.getCurrentCommand() == runningB);
}

TEST(nonInterruptibleCommandBlocksIncoming) {
    start();
    TestSubsystem sub;
    Counts a, b;
    CountingCommand cmdA(&a, &sub), cmdB(&b, &sub);
    cmdA.setInterruptible(false);
    scheduler().schedule(&cmdA);
    EXPECT(scheduler().schedule(&cmdB) == nullptr);
    EXPECT(a.interrupted == 0);
    EXPECT(b.initialize == 0);
}

TEST(commandsOnDifferentSubsystemsRunTogether) {
    start();
    TestSubsystem subA, subB;
    Counts a, b;
    CountingCommand cmdA(&a, &subA), cmdB(&b, &subB);
    scheduler().schedule(&cmdA);
    scheduler().schedule(&cmdB);
    scheduler().run();
    EXPECT(a.execute == 1);
    EXPECT(b.execute == 1);
    EXPECT(a.interrupted == 0);
}

TEST(finishingCommandFreesItsSubsystem) {
    start();
    TestSubsystem sub;
    Counts counts;
    CountingCommand cmd(&counts, &sub, 1);
    scheduler().schedule(&cmd);
    scheduler().run();
    EXPECT(scheduler().requiring(&sub) == nullptr);
    EXPECT(sub.getCurrentCommand() == nullptr);
}

// ============================================================================
// Subsystems and default commands
// ============================================================================

TEST(periodicRunsEveryLoopEvenWhenIdle) {
    start();
    TestSubsystem sub;
    scheduler().run();
    scheduler().run();
    scheduler().run();
    EXPECT(sub.periodicCalls == 3);
}

TEST(subsystemsCreatedBeforeBeginAreRegistered) {
    TestSubsystem sub;
    start();
    scheduler().run();
    EXPECT(sub.periodicCalls == 1);
}

TEST(defaultCommandRunsWhenIdle) {
    start();
    TestSubsystem sub;
    Counts counts;
    CountingCommand def(&counts, &sub);
    sub.setDefaultCommand(&def);
    scheduler().run();
    EXPECT(counts.initialize == 1);
    scheduler().run();
    EXPECT(counts.execute == 1);
}

TEST(defaultCommandIsNotDuplicated) {
    start();
    TestSubsystem sub;
    Counts counts;
    CountingCommand def(&counts, &sub);
    sub.setDefaultCommand(&def);
    for (int i = 0; i < 5; ++i) scheduler().run();
    EXPECT(counts.initialize == 1);
    EXPECT(scheduler().size() == 1);
}

TEST(defaultCommandResumesAfterOtherCommandEnds) {
    start();
    TestSubsystem sub;
    Counts defCounts, otherCounts;
    CountingCommand def(&defCounts, &sub);
    CountingCommand other(&otherCounts, &sub, 1);
    sub.setDefaultCommand(&def);
    scheduler().run();
    scheduler().schedule(&other);
    EXPECT(defCounts.interrupted == 1);
    scheduler().run();
    EXPECT(otherCounts.finished == 1);
    EXPECT(defCounts.initialize == 2);
}

TEST(defaultCommandSetBeforeBeginIsIgnored) {
    TestSubsystem sub;
    Counts counts;
    CountingCommand def(&counts, &sub);
    sub.setDefaultCommand(&def);
    start();
    scheduler().run();
    scheduler().run();
    EXPECT(counts.initialize == 0);
}

// ============================================================================
// Robot and scheduler state
// ============================================================================

TEST(disabledRobotDoesNotScheduleCommands) {
    scheduler().begin();
    Counts counts;
    CountingCommand cmd(&counts);
    EXPECT(scheduler().schedule(&cmd) == nullptr);
    EXPECT(counts.initialize == 0);
}

TEST(ignoringDisableRunsWhileDisabled) {
    scheduler().begin();
    Counts counts;
    CountingCommand cmd(&counts);
    auto always = cmd.ignoringDisable();
    EXPECT(scheduler().schedule(always.get()) != nullptr);
    scheduler().run();
    EXPECT(counts.execute == 1);
}

TEST(disablingRobotInterruptsRunningCommands) {
    start();
    Counts counts;
    CountingCommand cmd(&counts);
    scheduler().schedule(&cmd);
    scheduler().setRobotEnabled(false);
    scheduler().run();
    EXPECT(counts.interrupted == 1);
    EXPECT(scheduler().empty());
}

TEST(disabledSchedulerDoesNothing) {
    start();
    TestSubsystem sub;
    Counts counts;
    CountingCommand cmd(&counts);
    scheduler().disable();
    EXPECT(!scheduler().isEnabled());
    EXPECT(scheduler().schedule(&cmd) == nullptr);
    scheduler().run();
    EXPECT(sub.periodicCalls == 0);
}

// ============================================================================
// Commands changing the schedule from execute()
// ============================================================================

/// Calls `action` from execute()
class ActionCommand : public CommandHelper<ActionCommand> {
public:
    explicit ActionCommand(std::function<void()> action) : m_action(std::move(action)) {}
    void execute() override { m_action(); }
    bool isFinished() override { return false; }

private:
    std::function<void()> m_action;
};

TEST(scheduleInsideExecuteStartsAfterTheLoop) {
    start();
    Counts counts;
    CountingCommand target(&counts);
    ActionCommand starter([&] { scheduler().schedule(&target); });
    scheduler().schedule(&starter);
    scheduler().run();
    EXPECT(counts.initialize == 1);
    EXPECT(counts.execute == 0);
    scheduler().run();
    EXPECT(counts.execute == 1);
}

TEST(cancelOtherCommandInsideExecuteIsSafe) {
    start();
    Counts counts;
    CountingCommand target(&counts);
    CommandBase* running = nullptr;
    ActionCommand canceller([&] { scheduler().cancel(running); });
    scheduler().schedule(&canceller);
    running = scheduler().schedule(&target);
    scheduler().run();
    EXPECT(counts.interrupted == 1);
    EXPECT(scheduler().size() == 1);
}

TEST(cancelAllInsideExecuteIsSafe) {
    start();
    Counts counts;
    CountingCommand other(&counts);
    ActionCommand stopper([&] { scheduler().cancelAll(); });
    scheduler().schedule(&stopper);
    scheduler().schedule(&other);
    scheduler().run();
    EXPECT(counts.interrupted == 1);
    EXPECT(counts.execute == 0);
    EXPECT(scheduler().empty());
}

TEST(cancelItselfInsideExecuteIsSafe) {
    start();
    CommandBase* self = nullptr;
    ActionCommand quitter([&] { scheduler().cancel(self); });
    self = scheduler().schedule(&quitter);
    scheduler().run();
    EXPECT(scheduler().empty());
}

// ============================================================================
// Built-in commands and factories
// ============================================================================

TEST(waitCommandWaitsForItsDuration) {
    start();
    WaitCommand wait(0.5);
    scheduler().schedule(&wait);
    hosttest::advance(499);
    scheduler().run();
    EXPECT(scheduler().isScheduled(&wait));
    hosttest::advance(1);
    scheduler().run();
    EXPECT(scheduler().empty());
}

TEST(runOnceRunsActionOnceAndFinishes) {
    start();
    TestSubsystem sub;
    int calls = 0;
    auto cmd = sub.runOnce([&] { ++calls; });
    scheduler().schedule(cmd.get());
    scheduler().run();
    scheduler().run();
    EXPECT(calls == 1);
    EXPECT(scheduler().empty());
}

TEST(runRepeatsUntilCancelled) {
    start();
    TestSubsystem sub;
    int calls = 0;
    auto cmd = sub.run([&] { ++calls; });
    scheduler().schedule(cmd.get());
    scheduler().run();
    scheduler().run();
    scheduler().run();
    EXPECT(calls == 3);
    EXPECT(scheduler().isScheduled(cmd.get()));
}

TEST(runUntilStopsWhenConditionIsTrue) {
    start();
    TestSubsystem sub;
    int calls = 0;
    auto cmd = sub.runUntil([&] { ++calls; }, [&] { return calls >= 2; });
    scheduler().schedule(cmd.get());
    scheduler().run();
    EXPECT(!scheduler().empty());
    scheduler().run();
    EXPECT(scheduler().empty());
    EXPECT(calls == 2);
}

TEST(runForStopsAfterDuration) {
    start();
    TestSubsystem sub;
    int calls = 0;
    auto cmd = sub.runFor([&] { ++calls; }, 1.0);
    scheduler().schedule(cmd.get());
    scheduler().run();
    hosttest::advance(1000);
    scheduler().run();
    EXPECT(scheduler().empty());
    EXPECT(calls == 2);
}

TEST(factoryCommandsRequireTheirSubsystem) {
    TestSubsystem sub;
    std::vector<std::unique_ptr<CommandBase>> cmds;
    cmds.push_back(sub.runOnce([] {}));
    cmds.push_back(sub.run([] {}));
    cmds.push_back(sub.runUntil([] {}, [] { return true; }));
    cmds.push_back(sub.runFor([] {}, 1.0));
    for (const auto& cmd : cmds) {
        EXPECT(cmd->getRequiredSubsystems().size() == 1);
        EXPECT(cmd->getRequiredSubsystems()[0] == &sub);
    }
}

// ============================================================================
// Decorators
// ============================================================================

TEST(withTimeoutEndsCommandAfterTimeout) {
    start();
    Counts counts;
    CountingCommand cmd(&counts);
    auto timed = cmd.withTimeout(1.0);
    scheduler().schedule(timed.get());
    hosttest::advance(999);
    scheduler().run();
    EXPECT(counts.ended() == 0);
    hosttest::advance(1);
    scheduler().run();
    EXPECT(counts.ended() == 1);
    EXPECT(scheduler().empty());
}

TEST(withTimeoutEndsEarlyWhenCommandFinishes) {
    start();
    Counts counts;
    CountingCommand cmd(&counts, nullptr, 1);
    auto timed = cmd.withTimeout(10.0);
    scheduler().schedule(timed.get());
    scheduler().run();
    EXPECT(counts.finished == 1);
    EXPECT(scheduler().empty());
}

TEST(withTimeoutKeepsRequirements) {
    TestSubsystem sub;
    Counts counts;
    CountingCommand cmd(&counts, &sub);
    auto timed = cmd.withTimeout(1.0);
    EXPECT(timed->getRequiredSubsystems().size() == 1);
    EXPECT(timed->getRequiredSubsystems()[0] == &sub);
}

TEST(withNameRenamesCommand) {
    Counts counts;
    CountingCommand cmd(&counts);
    EXPECT(cmd.withName("Intake")->getName() == "Intake");
}

TEST(andThenRunsSecondCommandAfterFirst) {
    start();
    Counts a, b;
    CountingCommand first(&a, nullptr, 1), second(&b, nullptr, 1);
    auto both = first.andThen(&second);
    scheduler().schedule(both.get());
    EXPECT(a.initialize == 1);
    EXPECT(b.initialize == 0);
    scheduler().run();
    EXPECT(a.finished == 1);
    EXPECT(b.initialize == 1);
    scheduler().run();
    EXPECT(b.finished == 1);
    EXPECT(scheduler().empty());
}

// ============================================================================
// Command groups
// ============================================================================

TEST(sequentialGroupRunsCommandsInOrder) {
    start();
    Counts a, b;
    CountingCommand cmdA(&a, nullptr, 1), cmdB(&b, nullptr, 1);
    SequentialCommandGroup group(&cmdA, &cmdB);
    scheduler().schedule(&group);
    EXPECT(a.initialize == 1);
    EXPECT(b.initialize == 0);
    scheduler().run();
    EXPECT(a.finished == 1);
    EXPECT(b.initialize == 1);
    scheduler().run();
    EXPECT(b.finished == 1);
    EXPECT(scheduler().empty());
}

TEST(sequentialGroupRequiresEverySubsystem) {
    TestSubsystem subA, subB;
    Counts a, b;
    CountingCommand cmdA(&a, &subA), cmdB(&b, &subB);
    SequentialCommandGroup group(&cmdA, &cmdB);
    EXPECT(group.getRequiredSubsystems().size() == 2);
}

TEST(interruptingSequentialGroupEndsOnlyTheRunningCommand) {
    start();
    Counts a, b;
    CountingCommand cmdA(&a), cmdB(&b);
    SequentialCommandGroup group(&cmdA, &cmdB);
    CommandBase* running = scheduler().schedule(&group);
    scheduler().run();
    scheduler().cancel(running);
    EXPECT(a.interrupted == 1);
    EXPECT(b.ended() == 0);
}

TEST(parallelGroupRunsCommandsTogether) {
    start();
    TestSubsystem subA, subB;
    Counts a, b;
    CountingCommand cmdA(&a, &subA, 1), cmdB(&b, &subB, 2);
    ParallelCommandGroup group(&cmdA, &cmdB);
    scheduler().schedule(&group);
    EXPECT(a.initialize == 1);
    EXPECT(b.initialize == 1);
    scheduler().run();
    EXPECT(a.finished == 1);
    EXPECT(!scheduler().empty());
    scheduler().run();
    EXPECT(b.finished == 1);
    EXPECT(scheduler().empty());
}

TEST(parallelGroupEndsEachCommandOnce) {
    start();
    Counts a, b;
    CountingCommand cmdA(&a, nullptr, 1), cmdB(&b, nullptr, 2);
    ParallelCommandGroup group(&cmdA, &cmdB);
    scheduler().schedule(&group);
    scheduler().run();
    scheduler().run();
    EXPECT(a.ended() == 1);
    EXPECT(b.ended() == 1);
}

TEST(interruptingParallelGroupInterruptsRunningCommands) {
    start();
    Counts a, b;
    CountingCommand cmdA(&a, nullptr, 1), cmdB(&b);
    ParallelCommandGroup group(&cmdA, &cmdB);
    CommandBase* running = scheduler().schedule(&group);
    scheduler().run();
    scheduler().cancel(running);
    EXPECT(a.finished == 1);
    EXPECT(a.interrupted == 0);
    EXPECT(b.interrupted == 1);
}

TEST(abortsWhenParallelGroupSharesSubsystem) {
    TestSubsystem sub;
    Counts a, b;
    CountingCommand cmdA(&a, &sub), cmdB(&b, &sub);
    ParallelCommandGroup group(&cmdA, &cmdB);
}

TEST(groupRunsItsOwnCopyOfEachCommand) {
    start();
    Counts counts;
    CountingCommand cmd(&counts);
    SequentialCommandGroup group(&cmd);
    scheduler().schedule(&group);
    scheduler().schedule(&cmd);
    scheduler().run();
    EXPECT(counts.initialize == 2);
    EXPECT(counts.execute == 2);
    EXPECT(scheduler().size() == 2);
}

// ============================================================================
// CommandHelper
// ============================================================================

class ValueCommand : public CommandHelper<ValueCommand> {
public:
    ValueCommand(int value, std::string label) : m_value(value), m_label(std::move(label)) {}
    bool isFinished() override { return false; }
    int value() const { return m_value; }
    const std::string& label() const { return m_label; }

private:
    int m_value;
    std::string m_label;
};

TEST(commandHelperCloneCopiesEveryMember) {
    ValueCommand cmd(42, "intake");
    std::unique_ptr<CommandBase> copy(cmd.clone());
    auto* typed = dynamic_cast<ValueCommand*>(copy.get());
    EXPECT(typed != nullptr);
    EXPECT(typed != &cmd);
    EXPECT(typed->value() == 42);
    EXPECT(typed->label() == "intake");
}

TEST(commandHelperCloneKeepsRequirementsAndFlags) {
    TestSubsystem sub;
    Counts counts;
    CountingCommand cmd(&counts, &sub);
    cmd.setInterruptible(false);
    cmd.setRunsWhenDisabled(true);
    std::unique_ptr<CommandBase> copy(cmd.clone());
    EXPECT(copy->getRequiredSubsystems().size() == 1);
    EXPECT(copy->getInterruptionBehavior() == InterruptionBehavior::kCancelIncoming);
    EXPECT(copy->runsWhenDisabled());
}

// ============================================================================
// Names
// ============================================================================

class NamedSubsystem : public SubsystemBase {};

TEST(subsystemNameIsItsClassName) {
    NamedSubsystem sub;
    EXPECT(sub.getName() == "NamedSubsystem");
}

TEST(commandNameIsItsClassName) {
    ValueCommand cmd(1, "x");
    EXPECT(cmd.getName() == "ValueCommand");
}

// ============================================================================
// Controller bindings
// ============================================================================

TEST(onTrueSchedulesOncePerPress) {
    Controller controller(pros::E_CONTROLLER_MASTER);
    start();
    Counts counts;
    CountingCommand cmd(&counts, nullptr, 1);
    controller.A().onTrue(&cmd);
    controller.setButton(pros::E_CONTROLLER_DIGITAL_A, true);
    scheduler().run();
    EXPECT(counts.initialize == 1);
    scheduler().run();
    EXPECT(counts.initialize == 1);
    controller.setButton(pros::E_CONTROLLER_DIGITAL_A, false);
    scheduler().run();
    controller.setButton(pros::E_CONTROLLER_DIGITAL_A, true);
    scheduler().run();
    EXPECT(counts.initialize == 2);
}

TEST(onFalseSchedulesOnRelease) {
    Controller controller(pros::E_CONTROLLER_MASTER);
    start();
    Counts counts;
    CountingCommand cmd(&counts, nullptr, 1);
    controller.B().onFalse(&cmd);
    controller.setButton(pros::E_CONTROLLER_DIGITAL_B, true);
    scheduler().run();
    EXPECT(counts.initialize == 0);
    controller.setButton(pros::E_CONTROLLER_DIGITAL_B, false);
    scheduler().run();
    EXPECT(counts.initialize == 1);
}

TEST(whileTrueRunsWhileHeldAndCancelsOnRelease) {
    Controller controller(pros::E_CONTROLLER_MASTER);
    start();
    Counts counts;
    CountingCommand cmd(&counts);
    controller.R1().whileTrue(&cmd);
    controller.setButton(pros::E_CONTROLLER_DIGITAL_R1, true);
    scheduler().run();
    scheduler().run();
    EXPECT(counts.initialize == 1);
    EXPECT(counts.execute == 2);
    controller.setButton(pros::E_CONTROLLER_DIGITAL_R1, false);
    scheduler().run();
    EXPECT(counts.interrupted == 1);
    EXPECT(scheduler().empty());
}

TEST(whileTrueCommandThatFinishesStartsAgainOnNextPress) {
    Controller controller(pros::E_CONTROLLER_MASTER);
    start();
    Counts counts;
    CountingCommand cmd(&counts, nullptr, 1);
    controller.R2().whileTrue(&cmd);
    controller.setButton(pros::E_CONTROLLER_DIGITAL_R2, true);
    scheduler().run();
    EXPECT(counts.finished == 1);
    controller.setButton(pros::E_CONTROLLER_DIGITAL_R2, false);
    scheduler().run();
    EXPECT(counts.interrupted == 0);
    controller.setButton(pros::E_CONTROLLER_DIGITAL_R2, true);
    scheduler().run();
    EXPECT(counts.initialize == 2);
}

TEST(controllerCreatedAfterBeginIsPolled) {
    start();
    Controller controller(pros::E_CONTROLLER_PARTNER);
    Counts counts;
    CountingCommand cmd(&counts, nullptr, 1);
    controller.X().onTrue(&cmd);
    controller.setButton(pros::E_CONTROLLER_DIGITAL_X, true);
    scheduler().run();
    EXPECT(counts.initialize == 1);
}

TEST(joystickBindingTriggersAtPositiveThreshold) {
    Controller controller(pros::E_CONTROLLER_MASTER);
    start();
    Counts counts;
    CountingCommand cmd(&counts, nullptr, 1);
    controller.LeftJoyY(50).onTrue(&cmd);
    controller.setAnalog(pros::E_CONTROLLER_ANALOG_LEFT_Y, 49);
    scheduler().run();
    EXPECT(counts.initialize == 0);
    controller.setAnalog(pros::E_CONTROLLER_ANALOG_LEFT_Y, 50);
    scheduler().run();
    EXPECT(counts.initialize == 1);
    scheduler().run();
    EXPECT(counts.initialize == 1);
}

TEST(joystickBindingTriggersAtNegativeThreshold) {
    Controller controller(pros::E_CONTROLLER_MASTER);
    start();
    Counts counts;
    CountingCommand cmd(&counts, nullptr, 1);
    controller.RightJoyX(-50).onTrue(&cmd);
    controller.setAnalog(pros::E_CONTROLLER_ANALOG_RIGHT_X, -49);
    scheduler().run();
    EXPECT(counts.initialize == 0);
    controller.setAnalog(pros::E_CONTROLLER_ANALOG_RIGHT_X, -60);
    scheduler().run();
    EXPECT(counts.initialize == 1);
}

TEST(joystickWhileTrueCancelsWhenStickReturns) {
    Controller controller(pros::E_CONTROLLER_MASTER);
    start();
    Counts counts;
    CountingCommand cmd(&counts);
    controller.RightJoyY(30).whileTrue(&cmd);
    controller.setAnalog(pros::E_CONTROLLER_ANALOG_RIGHT_Y, 100);
    scheduler().run();
    EXPECT(counts.initialize == 1);
    controller.setAnalog(pros::E_CONTROLLER_ANALOG_RIGHT_Y, 0);
    scheduler().run();
    EXPECT(counts.interrupted == 1);
}

// ============================================================================
// Event callbacks
// ============================================================================

TEST(eventCallbacksSeeEveryLifecycleStep) {
    start();
    int initialized = 0, executed = 0, finished = 0, interrupted = 0;
    scheduler().onCommandInitialize([&](CommandBase*) { ++initialized; });
    scheduler().onCommandExecute([&](CommandBase*) { ++executed; });
    scheduler().onCommandFinish([&](CommandBase*) { ++finished; });
    scheduler().onCommandInterrupt([&](CommandBase*) { ++interrupted; });
    Counts a, b;
    CountingCommand quick(&a, nullptr, 1), forever(&b);
    scheduler().schedule(&quick);
    CommandBase* running = scheduler().schedule(&forever);
    scheduler().run();
    scheduler().cancel(running);
    EXPECT(initialized == 2);
    EXPECT(executed == 2);
    EXPECT(finished == 1);
    EXPECT(interrupted == 1);
}

// ============================================================================
// Loop monitoring and the watchdog extension
// ============================================================================

class RecordingMonitor : public LoopMonitor {
public:
    std::vector<std::string> events;
    void beginLoop() override { events.push_back("begin"); }
    void phaseDone(const char* name) override { events.push_back(name); }
    void endLoop() override { events.push_back("end"); }
};

TEST(loopMonitorSeesEveryPhaseInOrder) {
    start();
    RecordingMonitor monitor;
    scheduler().setLoopMonitor(&monitor);
    scheduler().run();
    std::vector<std::string> expected = {
        "begin", "subsystems.periodic()", "controllers.poll()", "commands.execute()", "defaults.schedule()", "end"};
    EXPECT(monitor.events == expected);
}

TEST(noLoopMonitorByDefault) {
    start();
    scheduler().run();
    RecordingMonitor monitor;
    scheduler().setLoopMonitor(&monitor);
    scheduler().setLoopMonitor(nullptr);
    scheduler().run();
    EXPECT(monitor.events.empty());
}

/// Takes `ms` of loop time in periodic()
class SlowSubsystem : public SubsystemBase {
public:
    std::uint32_t ms = 0;
    void periodic() override { hosttest::advance(ms); }
};

TEST(watchdogReportsSlowLoops) {
    start();
    SlowSubsystem sub;
    scheduler().setLoopMonitor(&Watchdog::getInstance());
    sub.ms = 25;
    scheduler().run();
    EXPECT(Watchdog::getInstance().hasSlowEpochs());
    EXPECT(Watchdog::getInstance().getTotalTime() == 25);
}

TEST(watchdogIgnoresFastLoops) {
    start();
    SlowSubsystem sub;
    scheduler().setLoopMonitor(&Watchdog::getInstance());
    sub.ms = 2;
    scheduler().run();
    EXPECT(!Watchdog::getInstance().hasSlowEpochs());
}

TEST(watchdogThresholdChangesWhichPhasesAreSlow) {
    start();
    SlowSubsystem sub;
    scheduler().setLoopMonitor(&Watchdog::getInstance());
    EXPECT(Watchdog::getInstance().getThreshold() == 5);
    Watchdog::getInstance().setThreshold(10);
    EXPECT(Watchdog::getInstance().getThreshold() == 10);
    sub.ms = 8;    // over the default 5ms, under the new 10ms
    scheduler().run();
    EXPECT(!Watchdog::getInstance().hasSlowEpochs());
    sub.ms = 12;   // over 10ms, though the whole loop is still under 20ms
    scheduler().run();
    EXPECT(Watchdog::getInstance().hasSlowEpochs());
}

TEST(watchdogThresholdDoesNotChangeTheLoopLimit) {
    start();
    SlowSubsystem sub;
    scheduler().setLoopMonitor(&Watchdog::getInstance());
    Watchdog::getInstance().setThreshold(100);
    sub.ms = 25;   // under the phase threshold, but over the 20ms loop time
    scheduler().run();
    EXPECT(Watchdog::getInstance().hasSlowEpochs());
}
