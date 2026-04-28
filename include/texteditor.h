#ifndef TEXTEDITOR_H
#define TEXTEDITOR_H

#include "fat16.h"

void texteditor_run(void);
void texteditor_handle_key(char key);
void texteditor_tick(void);   /* call from IRQ0 ~18 Hz for cursor blink */
void texteditor_set_filesystem(fat16_fs_t *fs);
void texteditor_save_current(void);
void texteditor_load_current(void);
void texteditor_delete_current(void);

#endif
