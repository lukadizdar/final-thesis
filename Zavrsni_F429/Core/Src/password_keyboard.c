#include "lvgl/lvgl.h"
#include "main.h"

static lv_obj_t* ap_screen = NULL;
static lv_obj_t* pwkb_screen = NULL;
static lv_obj_t* ipkb_screen = NULL;
static lv_obj_t* kb_ta = NULL;
static lv_obj_t* kb_ta_ip = NULL;
static lv_obj_t* setup_screen = NULL;
static lv_obj_t* humi_widget_screen = NULL;
static lv_obj_t *temp_label;
static lv_obj_t *humi_label;
static lv_obj_t *setup_label;
static lv_obj_t *list;

uint8_t cwjap_send_ready = 0;
uint8_t cipstart_send_ready = 0;

static void ap_btn_event_handler(lv_event_t * e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t* btn = lv_event_get_target(e);
    lv_obj_t* list = lv_event_get_user_data(e);

    if(code == LV_EVENT_CLICKED) {
        const char *ssid = lv_list_get_btn_text(list, btn);
        if(ssid) {
            strncpy(selected_ssid, ssid, SSID_BUFFER_LEN - 1);
            selected_ssid[SSID_BUFFER_LEN - 1] = '\0';
        }
    }
    lv_textarea_set_text(kb_ta, "");
    lv_group_focus_obj(kb_ta);
    lv_scr_load(pwkb_screen);
}

static void keyboard_event_handler(lv_event_t * e) {
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_READY) {
        const char *pw = lv_textarea_get_text(kb_ta);
        strncpy(wifi_password, pw, PASSWORD_BUFFER_LEN - 1);
        wifi_password[PASSWORD_BUFFER_LEN - 1] = '\0';
        sprintf(cwjap_buffer, "AT+CWJAP=\"%s\",\"%s\"\r\n", selected_ssid, wifi_password);
        cwjap_send_ready = 1;
        lv_textarea_set_text(kb_ta, "");
        lv_group_focus_obj(kb_ta);
    }
}

static void back_btn_event_handler(lv_event_t * e) {
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED) {
        show_ap();
    }
}
static void back_btn_event_handler_ip(lv_event_t * e) {
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED) {
        show_pw_keyboard();
    }
}



void ip_keyboard_event_handler(lv_event_t * e) {
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_READY) {
        const char * text = lv_textarea_get_text(kb_ta_ip);
        strncpy(ip_buffer, text, IP_BUFFER_LEN - 1);
        ip_buffer[IP_BUFFER_LEN - 1] = '\0';
        sprintf(esp32_buffer, "AT+CIPSTART=\"TCP\",\"%s\",5500\r\n", ip_buffer);
        cipstart_send_ready = 1;
        lv_textarea_set_text(kb_ta_ip, "");
        lv_group_focus_obj(kb_ta_ip);

    }
}

void keyboard_create_ui(void) {

	pwkb_screen = lv_obj_create(NULL);

    kb_ta = lv_textarea_create(pwkb_screen);
    lv_obj_set_size(kb_ta, 300, 50);
    lv_obj_align(kb_ta, LV_ALIGN_TOP_MID, 0, 20);
    lv_textarea_set_placeholder_text(kb_ta, "Enter Wi-Fi password:");

    // Create a keyboard
    lv_obj_t *kb = lv_keyboard_create(pwkb_screen);
    lv_keyboard_set_textarea(kb, kb_ta);  // Link the keyboard to the text area
    lv_obj_add_event_cb(kb, keyboard_event_handler, LV_EVENT_ALL, NULL);

    // Create a "Back" button
    lv_obj_t *back_btn = lv_btn_create(pwkb_screen);
    lv_obj_align(back_btn, LV_ALIGN_RIGHT_MID, -10, -25);
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "Return");
    lv_obj_center(back_label);
    lv_obj_add_event_cb(back_btn, back_btn_event_handler, LV_EVENT_CLICKED, NULL);
}


void ap_list_create_ui() {
    ap_screen = lv_obj_create(NULL);
    lv_obj_set_size(ap_screen, 240, 320);

    lv_obj_t *container = lv_obj_create(ap_screen);
    lv_obj_set_flex_flow(container, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_size(container, 240, 320);
    lv_obj_align(container, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_scrollbar_mode(container, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_pad_all(container, 10, 0);

    lv_obj_t *label = lv_label_create(container);
    lv_label_set_text(label, "Wi-Fi Access Points");
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(label, LV_PCT(100));
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);

    list = lv_list_create(container);
    lv_obj_set_size(list, 220, 260);
}

void keyboard_create_ui_ip(void) {
    ipkb_screen = lv_obj_create(NULL);

    kb_ta_ip = lv_textarea_create(ipkb_screen);
    lv_obj_set_size(kb_ta_ip, 300, 50);
    lv_obj_align(kb_ta_ip, LV_ALIGN_TOP_MID, 0, 20);
    lv_textarea_set_placeholder_text(kb_ta_ip, "Enter IP address:");

    lv_textarea_set_text(kb_ta_ip, "192.168."); //pre filling

    // Use built-in numeric keyboard
    lv_obj_t *kb = lv_keyboard_create(ipkb_screen);
    lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_NUMBER);
    lv_keyboard_set_textarea(kb, kb_ta_ip);
    lv_obj_add_event_cb(kb, ip_keyboard_event_handler, LV_EVENT_ALL, NULL);

    // Back button
    lv_obj_t *back_btn = lv_btn_create(ipkb_screen);
    lv_obj_align(back_btn, LV_ALIGN_RIGHT_MID, -10, -25);
    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "Return");
    lv_obj_center(back_label);
    lv_obj_add_event_cb(back_btn, back_btn_event_handler_ip, LV_EVENT_CLICKED, NULL);
}


void sensor_widget_create_ui(void) {
    humi_widget_screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(humi_widget_screen, lv_color_hex(0xf5f5f5), 0);
    lv_obj_set_style_bg_opa(humi_widget_screen, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(humi_widget_screen, 20, 0);
    lv_obj_t *title = lv_label_create(humi_widget_screen);
    lv_label_set_text(title, "Sensor readings:");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, -5);

    lv_obj_t *container = lv_obj_create(humi_widget_screen);
    lv_obj_set_size(container, 300, 150);
    lv_obj_center(container);
    lv_obj_set_flex_flow(container, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(container, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(container, 15, 0);
    lv_obj_set_style_radius(container, 10, 0);

    lv_obj_t *temp_box = lv_obj_create(container);
    lv_obj_set_size(temp_box, 200, 200);
    lv_obj_set_flex_flow(temp_box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(temp_box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_bg_color(temp_box, lv_color_hex(0xffdddd), 0);

    lv_obj_t *temp_icon = lv_label_create(temp_box);
    lv_label_set_text(temp_icon, "Temperature");

    temp_label = lv_label_create(temp_box);
    lv_label_set_text(temp_label, "24.55");
    lv_obj_set_style_text_font(temp_label, &lv_font_montserrat_14, 0);

    lv_obj_t *humi_box = lv_obj_create(container);
    lv_obj_set_size(humi_box, 200, 200);
    lv_obj_set_flex_flow(humi_box, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(humi_box, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_bg_color(humi_box, lv_color_hex(0xddf7ff), 0);

    lv_obj_t *humi_icon = lv_label_create(humi_box);
    lv_label_set_text(humi_icon, "Humidity:");
    humi_label = lv_label_create(humi_box);
    lv_label_set_text(humi_label, "50.3");
    lv_obj_set_style_text_font(humi_label, &lv_font_montserrat_14, 0);
}



void setup_screen_ui(void) {
    setup_screen = lv_obj_create(NULL);

    setup_label = lv_label_create(setup_screen);
    lv_label_set_text(setup_label, "Searching Access Points...");
    lv_obj_center(setup_label);

}
void update_headings(float temp, float hum) {
    char string_temperature[32] = {0};
    snprintf(string_temperature,sizeof(string_temperature), "%.2f", temp);
    lv_label_set_text(temp_label, string_temperature);
    char string_humidity[32] = {0};
    snprintf(string_humidity,sizeof(string_humidity), "%.2f", hum);
    lv_label_set_text(humi_label, string_humidity);
}


void show_temp_hum() {
	lv_scr_load(humi_widget_screen);
}

void show_setup_screen(void) {
	lv_scr_load(setup_screen);
}

void fill_list() {
    char* token = strtok(cwlap_buffer, "\r\n");
    while(token != NULL) {
        lv_obj_t *btn = lv_list_add_btn(list, NULL, token);
        lv_obj_add_event_cb(btn, ap_btn_event_handler, LV_EVENT_CLICKED, NULL);
        token = strtok(NULL, "\r\n");
    }
}
void setup_screen_set_label(char* buffer) {
	lv_label_set_text(setup_label, buffer);
}


void show_ip_keyboard() {
	lv_scr_load(ipkb_screen);
}

void show_ap() {
    lv_scr_load(ap_screen);
}

void show_pw_keyboard(void) {
    lv_scr_load(pwkb_screen);
}

