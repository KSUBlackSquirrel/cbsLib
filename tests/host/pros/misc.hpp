// Stand-in for PROS's pros/misc.hpp: a Controller whose buttons and sticks the tests set.
// get_digital_new_press()/get_digital_new_release() report each change once per
// button, like the real controller.
#pragma once

#include <cstdint>
#include <map>

namespace pros {

enum controller_id_e_t { E_CONTROLLER_MASTER = 0, E_CONTROLLER_PARTNER };

enum controller_analog_e_t {
    E_CONTROLLER_ANALOG_LEFT_X = 0,
    E_CONTROLLER_ANALOG_LEFT_Y,
    E_CONTROLLER_ANALOG_RIGHT_X,
    E_CONTROLLER_ANALOG_RIGHT_Y
};

enum controller_digital_e_t {
    E_CONTROLLER_DIGITAL_L1 = 6,
    E_CONTROLLER_DIGITAL_L2,
    E_CONTROLLER_DIGITAL_R1,
    E_CONTROLLER_DIGITAL_R2,
    E_CONTROLLER_DIGITAL_UP,
    E_CONTROLLER_DIGITAL_DOWN,
    E_CONTROLLER_DIGITAL_LEFT,
    E_CONTROLLER_DIGITAL_RIGHT,
    E_CONTROLLER_DIGITAL_X,
    E_CONTROLLER_DIGITAL_B,
    E_CONTROLLER_DIGITAL_Y,
    E_CONTROLLER_DIGITAL_A
};

class Controller {
public:
    explicit Controller(controller_id_e_t id) : m_id(id) {}
    virtual ~Controller() = default;

    std::int32_t get_analog(controller_analog_e_t channel) { return m_analog[channel]; }
    std::int32_t get_digital(controller_digital_e_t button) { return m_digital[button]; }

    std::int32_t get_digital_new_press(controller_digital_e_t button) {
        bool pressed = m_digital[button] && !m_seenPressed[button];
        m_seenPressed[button] = m_digital[button];
        return pressed;
    }

    std::int32_t get_digital_new_release(controller_digital_e_t button) {
        bool released = !m_digital[button] && m_seenHeld[button];
        m_seenHeld[button] = m_digital[button];
        return released;
    }

    // Test hooks

    void setButton(controller_digital_e_t button, bool held) { m_digital[button] = held; }
    void setAnalog(controller_analog_e_t channel, std::int32_t value) { m_analog[channel] = value; }

private:
    controller_id_e_t m_id;
    std::map<controller_digital_e_t, bool> m_digital;
    std::map<controller_digital_e_t, bool> m_seenPressed;
    std::map<controller_digital_e_t, bool> m_seenHeld;
    std::map<controller_analog_e_t, std::int32_t> m_analog;
};

} // namespace pros
