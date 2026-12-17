#ifndef __APP_LV_GUI_H
#define __APP_LV_GUI_H

void lv_gui(void);

void gui_set_speed(int val);

void gui_set_rpm(int val);

void gui_set_fuel(int val);

void gui_set_temp(int val);

void gui_set_time(int h, int m, int s);

void gui_set_date(int y, int m, int d);

void gui_set_range(int val);

void gui_set_icon_car(int state);

void gui_set_icon_seatbelt(int state);

void gui_set_icon_warning(int state);

void gui_set_icon_brake(int state);

void gui_set_wifi(int connected);

void gui_set_ota_available(int available);

void gui_set_ota_download_callback(void (*cb)(void));

void gui_ota_download_failed(void);

void gui_set_version(const char *ver);

#endif
