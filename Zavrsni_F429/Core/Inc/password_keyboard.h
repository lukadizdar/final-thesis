#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "lvgl/lvgl.h"

void ip_keyboard_event_handler(lv_event_t * e);
void back_btn_event_handler(lv_event_t * e);

void keyboard_create_ui(void);
void ap_list_create_ui(void);
void confirm_send_ui(void);

void show_ap(void);
void show_pw_keyboard(void);
void show_confirm(void);
void setup_screen_ui(void);
void show_setup_screen(void);
void update_headings(float temp, float hum);
void setup_screen_set_label(char* buffer);
void fill_list();
void show_temp_hum();
void show_ip_keyboard();
void keyboard_create_ui_ip();
void sensor_widget_create_ui();


extern uint8_t cwjap_send_ready;
extern uint8_t cipstart_send_ready;

#endif
