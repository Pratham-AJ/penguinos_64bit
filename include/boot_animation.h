/**
 * Boot Animation for PenguinOS
 * Professional splash screen and boot sequence
 */

#ifndef BOOT_ANIMATION_H
#define BOOT_ANIMATION_H

#include <stdint.h>
#include "fb.h"

/* Boot animation stages */
typedef enum {
    BOOT_STAGE_SPLASH = 0,
    BOOT_STAGE_LOGO = 1,
    BOOT_STAGE_INIT = 2,
    BOOT_STAGE_READY = 3
} boot_stage_t;

/* Initialize boot animation */
void boot_animation_init(void);

/* Draw splash screen (initial logo reveal) */
void boot_animation_splash(void);

/* Draw main boot screen with progress */
void boot_animation_draw(boot_stage_t stage, uint32_t progress);

/* Update boot progress bar */
void boot_animation_set_progress(uint32_t current, uint32_t total);

/* Transition to desktop (fade out) */
void boot_animation_transition_to_desktop(void);

#endif /* BOOT_ANIMATION_H */
