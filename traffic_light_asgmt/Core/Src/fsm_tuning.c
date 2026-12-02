/*
 * fsm_tuning.c
 *
 * Tuning / Configuration mode FSM (MODE_CONFIG).
 * No HAL calls allowed here: all hardware operations go through Step 5 modules.
 */

#include "fsm_tuning.h"
#include "global.h"
#include "button.h"
#include "traffic_light.h"
#include "lcd.h"

static uint8_t s_blink_on = 0U;
static uint8_t s_combo_reset_latched = 0U;

static void validate_config_values(void) {
    g_config_error = CONFIG_OK;

    if (g_time_preview.red <= g_time_preview.yellow) {
        g_config_error = CONFIG_ERR_RED_LE_YELLOW;
    } else if (g_time_preview.red <= g_time_preview.green) {
        g_config_error = CONFIG_ERR_RED_LE_GREEN;
    } else if (g_time_preview.red != (uint8_t)(g_time_preview.yellow + g_time_preview.green)) {
        g_config_error = CONFIG_ERR_RED_NE_Y_PLUS_G;
    }
}

void fsm_tuning_lcd_draw(void) {
    if (status == INVALID) {
        lcd_goto_XY(0, 0);
        lcd_send_string("CONFIG ERR      ");
        lcd_goto_XY(1, 0);
        switch (g_config_error) {
        case CONFIG_ERR_RED_LE_YELLOW:
            lcd_send_string("RED <= YELLOW   ");
            break;
        case CONFIG_ERR_RED_LE_GREEN:
            lcd_send_string("RED <= GREEN    ");
            break;
        case CONFIG_ERR_RED_NE_Y_PLUS_G:
            lcd_send_string("R != Y + G      ");
            break;
        default:
            lcd_send_string("INVALID TIME    ");
            break;
        }
        return;
    }

    uint8_t val = 0U;
    lcd_goto_XY(0, 0);
    switch (g_config_item) {
    case CONFIG_ITEM_RED:
        lcd_send_string("CONFIG RED      ");
        val = g_time_preview.red;
        break;
    case CONFIG_ITEM_YELLOW:
        lcd_send_string("CONFIG YELLOW   ");
        val = g_time_preview.yellow;
        break;
    case CONFIG_ITEM_GREEN:
        lcd_send_string("CONFIG GREEN    ");
        val = g_time_preview.green;
        break;
    default:
        lcd_send_string("CONFIG ???      ");
        break;
    }

    lcd_goto_XY(1, 0);
    lcd_send_string("TIME = ");
    lcd_send_number_2d(val);
    lcd_send_string("s      ");
}

static uint8_t adjust_value(uint8_t *v) {
    uint8_t old      = *v;
    uint8_t inc_down = isButtonDown(BTN_INC);
    uint8_t dec_down = isButtonDown(BTN_DEC);

    if (!inc_down && !dec_down) {
        s_combo_reset_latched = 0U;
    }

    /* Hold BTN_2 (INC) + BTN_3 (DEC) together >= 500 ms -> reset value to 1 */
    if (inc_down && dec_down) {
        if (isButtonLongPressed(BTN_INC) || isButtonLongPressed(BTN_DEC) ||
            isButtonHold(BTN_INC) || isButtonHold(BTN_DEC)) {
            *v = TIME_MIN_S;
            s_combo_reset_latched = 1U;
        }
        (void)isButtonPressed(BTN_INC);
        (void)isButtonPressed(BTN_DEC);
        return (*v != old) ? 1U : 0U;
    }

    /* Ignore trailing release events right after a 2-button reset */
    if (s_combo_reset_latched) {
        (void)isButtonPressed(BTN_INC);
        (void)isButtonLongPressed(BTN_INC);
        (void)isButtonHold(BTN_INC);
        (void)isButtonPressed(BTN_DEC);
        (void)isButtonLongPressed(BTN_DEC);
        (void)isButtonHold(BTN_DEC);
        return 0U;
    }

    /* Single button: short press or continuous hold increment / decrement */
    if (isButtonPressed(BTN_INC) || isButtonLongPressed(BTN_INC) || isButtonHold(BTN_INC)) {
        *v = (*v >= TIME_MAX_S) ? TIME_MIN_S : (uint8_t)(*v + 1U);
    } else if (isButtonPressed(BTN_DEC) || isButtonLongPressed(BTN_DEC) || isButtonHold(BTN_DEC)) {
        *v = (*v <= TIME_MIN_S) ? TIME_MAX_S : (uint8_t)(*v - 1U);
    }

    return (*v != old) ? 1U : 0U;
}

static void save_and_exit_to_auto(void) {
    g_time_cfg            = g_time_preview;
    s_blink_on            = 0U;
    s_combo_reset_latched = 0U;
    g_config_error        = CONFIG_OK;
    button_clear_all();
    g_mode = MODE_NORMAL;
    status = INIT;
}

void fsm_tuning_run(void) {
    if (g_mode != MODE_CONFIG) {
        return;
    }

    switch (status) {
    case INIT:
        g_time_preview = g_time_cfg;
        g_config_item  = CONFIG_ITEM_RED;
        g_config_error        = CONFIG_OK;
        s_blink_on            = 0U;
        s_combo_reset_latched = 0U;
        traffic_set(1U, OFF);
        traffic_set(2U, OFF);
        status = SET_RED;
        g_lcd_dirty = 1U;
        break;

    case SET_RED:
        if (adjust_value(&g_time_preview.red)) {
            g_lcd_dirty = 1U;
        }
        if (isButtonPressed(BTN_SET)) {
            g_config_item = CONFIG_ITEM_YELLOW;
            status        = SET_YELLOW;
            g_lcd_dirty = 1U;
        }
        break;

    case SET_YELLOW:
        if (adjust_value(&g_time_preview.yellow)) {
            g_lcd_dirty = 1U;
        }
        if (isButtonPressed(BTN_SET)) {
            g_config_item = CONFIG_ITEM_GREEN;
            status        = SET_GREEN;
            g_lcd_dirty = 1U;
        }
        break;

    case SET_GREEN:
        if (adjust_value(&g_time_preview.green)) {
            g_lcd_dirty = 1U;
        }
        if (isButtonPressed(BTN_SET)) {
            validate_config_values();
            if (g_config_error == CONFIG_OK) {
                save_and_exit_to_auto();
            } else {
                status = INVALID;
                g_lcd_dirty = 1U;
            }
        }
        break;

    case INVALID:
        if (isButtonPressed(BTN_SET)) {
            g_time_preview = g_time_cfg;
            g_config_item  = CONFIG_ITEM_RED;
            g_config_error = CONFIG_OK;
            status         = SET_RED;
            g_lcd_dirty = 1U;
        }
        break;

    default:
        break;
    }
}

void fsm_tuning_blink(void) {
    if (g_mode != MODE_CONFIG) {
        return;
    }

    s_blink_on ^= 1U;
    if (!s_blink_on) {
        traffic_set(1U, OFF);
        traffic_set(2U, OFF);
        return;
    }

    Color_t c = RED;
    if (status == SET_YELLOW) {
        c = YELLOW;
    } else if (status == SET_GREEN) {
        c = GREEN;
    }

    traffic_set(1U, c);
    traffic_set(2U, c);
}
