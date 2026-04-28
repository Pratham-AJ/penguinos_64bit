#ifndef EXPLORER_H
#define EXPLORER_H

#include <stdint.h>

/*
 * Launch file explorer
 * This becomes mode 4 in the desktop system
 */
void explorer_run(void);

/*
 * Handle keyboard input in explorer
 */
void explorer_handle_key(char key);

/*
 * Called by timer IRQ (~18 Hz) for animations
 */
void explorer_tick(void);

#endif
