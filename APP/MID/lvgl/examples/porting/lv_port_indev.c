#if 1

#include "lv_port_indev.h"
#include "lvgl.h"
#include "touch.h"
#include "ili9341.h"
#include <stdio.h>

static void touchpad_init(void);
static void touchpad_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
static bool touchpad_is_pressed(void);
static void touchpad_get_xy(lv_coord_t * x, lv_coord_t * y);

static void mouse_init(void);
static void mouse_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
static bool mouse_is_pressed(void);
static void mouse_get_xy(lv_coord_t * x, lv_coord_t * y);

static void keypad_init(void);
static void keypad_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
static uint32_t keypad_get_key(void);

static void encoder_init(void);
static void encoder_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
static void encoder_handler(void);

static void button_init(void);
static void button_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
static int8_t button_get_pressed_id(void);
static bool button_is_pressed(uint8_t id);

lv_indev_t * indev_touchpad;
lv_indev_t * indev_mouse;
lv_indev_t * indev_keypad;
lv_indev_t * indev_encoder;
lv_indev_t * indev_button;

static int32_t encoder_diff;
static lv_indev_state_t encoder_state;

void lv_port_indev_init(void)
{

    static lv_indev_drv_t indev_drv;

    touchpad_init();

    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touchpad_read;
    indev_touchpad = lv_indev_drv_register(&indev_drv);

}

static int _cal_done = 0;

static void touchpad_init(void)
{

    tp_dev.touchtype = 1;
    tp_dev.xfac     = -0.09143f;
    tp_dev.xoff     =  347;
    tp_dev.yfac     =  0.06857f;
    tp_dev.yoff     =  -21;

    printf("[TP] INIT xf*1e6=%d yf*1e6=%d xo=%d yo=%d tt=%d\r\n",
           (int)(tp_dev.xfac*1e6f), (int)(tp_dev.yfac*1e6f),
           tp_dev.xoff, tp_dev.yoff, tp_dev.touchtype);

    _cal_done = 0;
}

static void touchpad_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{
    static lv_coord_t last_x = 0;
    static lv_coord_t last_y = 0;
    static uint8_t last_state = LV_INDEV_STATE_REL;

    if(touchpad_is_pressed()) {
        touchpad_get_xy(&last_x, &last_y);
        data->state = LV_INDEV_STATE_PR;
    } else {
        data->state = LV_INDEV_STATE_REL;
    }

    data->point.x = last_x;
    data->point.y = last_y;

    if (data->state != last_state) {
        last_state = data->state;
        if (data->state == LV_INDEV_STATE_PR)
            printf("[TP] PRESS at (%d,%d)\r\n", last_x, last_y);
        else
            printf("[TP] RELEASE\r\n");
    }
}

static bool touchpad_is_pressed(void)
{
    return !PEN_READ();
}

static void touchpad_get_xy(lv_coord_t * x, lv_coord_t * y)
{
    static lv_coord_t last_x = 0;
    static lv_coord_t last_y = 0;

    uint16_t raw_x, raw_y;
    TP_Read_XY(&raw_x, &raw_y);

    lv_coord_t cal_x = (lv_coord_t)(tp_dev.xfac * (float)raw_x + (float)tp_dev.xoff);
    lv_coord_t cal_y = (lv_coord_t)(tp_dev.yfac * (float)raw_y + (float)tp_dev.yoff);
    cal_y = (lv_coord_t)lcddev.height - cal_y;

    if (!_cal_done) {
        _cal_done = 1;
        printf("[TP] raw=(%u,%u) cal=(%d,%d)\r\n", raw_x, raw_y, cal_x, cal_y);
    }

    *x = cal_x;
    *y = cal_y;
    last_x = cal_x;
    last_y = cal_y;
}

static void mouse_init(void)
{

}

static void mouse_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{

    mouse_get_xy(&data->point.x, &data->point.y);

    if(mouse_is_pressed()) {
        data->state = LV_INDEV_STATE_PR;
    }
    else {
        data->state = LV_INDEV_STATE_REL;
    }
}

static bool mouse_is_pressed(void)
{

    return false;
}

static void mouse_get_xy(lv_coord_t * x, lv_coord_t * y)
{

    (*x) = 0;
    (*y) = 0;
}

static void keypad_init(void)
{

}

static void keypad_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{
    static uint32_t last_key = 0;

    mouse_get_xy(&data->point.x, &data->point.y);

    uint32_t act_key = keypad_get_key();
    if(act_key != 0) {
        data->state = LV_INDEV_STATE_PR;

        switch(act_key) {
            case 1:
                act_key = LV_KEY_NEXT;
                break;
            case 2:
                act_key = LV_KEY_PREV;
                break;
            case 3:
                act_key = LV_KEY_LEFT;
                break;
            case 4:
                act_key = LV_KEY_RIGHT;
                break;
            case 5:
                act_key = LV_KEY_ENTER;
                break;
        }

        last_key = act_key;
    }
    else {
        data->state = LV_INDEV_STATE_REL;
    }

    data->key = last_key;
}

static uint32_t keypad_get_key(void)
{

    return 0;
}

static void encoder_init(void)
{

}

static void encoder_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{

    data->enc_diff = encoder_diff;
    data->state = encoder_state;
}

static void encoder_handler(void)
{

    encoder_diff += 0;
    encoder_state = LV_INDEV_STATE_REL;
}

static void button_init(void)
{

}

static void button_read(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{

    static uint8_t last_btn = 0;

    int8_t btn_act = button_get_pressed_id();

    if(btn_act >= 0) {
        data->state = LV_INDEV_STATE_PR;
        last_btn = btn_act;
    }
    else {
        data->state = LV_INDEV_STATE_REL;
    }

    data->btn_id = last_btn;
}

static int8_t button_get_pressed_id(void)
{
    uint8_t i;

    for(i = 0; i < 2; i++) {

        if(button_is_pressed(i)) {
            return i;
        }
    }

    return -1;
}

static bool button_is_pressed(uint8_t id)
{

    return false;
}

#else

typedef int keep_pedantic_happy;
#endif
