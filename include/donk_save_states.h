#ifndef __DK64_SAVE_STATES_HPP__
#define __DK64_SAVE_STATES_HPP__

#include "librecomp/config.hpp"

namespace dk64::save_states {
    // Adds the Save States and Save State Notifications options to the graphics tab and registers the runtime's
    // safe point callback. Call between create_graphics_tab() and recompui::config::finalize().
    void add_graphics_options(recomp::config::Config &config);

    // Registers the runtime's safe point callback (the states are taken and loaded at its moments).
    void init();

    // The Save States option's value (Graphics tab). Off, the keys do nothing.
    void set_enabled(bool enabled);

    // Reads the keys and the gamepad's chords, once a frame from the main thread (src/main.cpp, update_gfx).
    void poll();

    // The next slot, 1 to 9 and round.
    void next_slot();

    // Waits (a few seconds at most) for the states being written, at exit.
    void wait_for_writes();
}

#endif
