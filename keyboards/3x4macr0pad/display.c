// Copyright 2025 Memetelve
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include <qp.h>
#include "graphics/robotomono20.qff.c"

static painter_device_t      lcd;
static painter_font_handle_t font;
static uint8_t               last_layer = 0xFF;

void keyboard_post_init_kb(void) {
    // Enable backlight pin
    gpio_set_pin_output(LCD_BL_PIN);
    gpio_write_pin_high(LCD_BL_PIN);

    // Initialize the ST7789 display 240x280
    lcd = qp_st7789_make_spi_device(280, 240, LCD_CS_PIN, LCD_DC_PIN, LCD_RST_PIN, LCD_SPI_DIVISOR, 3);

    if (!qp_init(lcd, QP_ROTATION_0)) {
        return;
    }

    // Set viewport offset for 240x280 ST7789 v1.4
    qp_set_viewport_offsets(lcd, 0, 20);

    qp_power(lcd, true);

    // Load font
    font = qp_load_font_mem(font_robotomono20);

    // Clear screen to black
    qp_rect(lcd, 0, 0, 279, 239, 0, 0, 0, true);

    // Draw initial layer
    last_layer = 0xFF; // Force redraw

    keyboard_post_init_user();
}

void draw_key_grid(uint8_t layer) {
    // Clear screen
    qp_rect(lcd, 0, 0, 239, 279, 0, 0, 0, true);

    // Draw keyboard name at top (centered)
    int16_t title_width = qp_textwidth(font, "0x6D38");
    uint8_t title_x     = (240 - title_width) / 2;
    qp_drawtext_recolor(lcd, title_x, 5, font, "0x6D38", 255, 255, 255, 0, 0, 0);

    // Key layout: 3 cols × 4 rows (with padding for rounded display edges)
    const uint8_t key_width  = 66;
    const uint8_t key_height = 50;
    const uint8_t padding    = 4;
    const uint8_t start_x    = 15;
    const uint8_t start_y    = 35;

    for (uint8_t row = 0; row < 4; row++) {
        for (uint8_t col = 0; col < 3; col++) {
            uint8_t x = start_x + col * (key_width + padding);
            uint8_t y = start_y + row * (key_height + padding);

            // Draw rounded rectangle with gray border
            const uint8_t radius = 6;

            // Draw main gray rectangles (horizontal and vertical bars)
            qp_rect(lcd, x + radius, y, x + key_width - radius - 1, y + key_height - 1, 128, 128, 128, true);
            qp_rect(lcd, x, y + radius, x + radius - 1, y + key_height - radius - 1, 128, 128, 128, true);
            qp_rect(lcd, x + key_width - radius, y + radius, x + key_width - 1, y + key_height - radius - 1, 128, 128, 128, true);

            // Draw gray circles at corners for rounded effect
            qp_circle(lcd, x + radius, y + radius, radius, 128, 128, 128, true);
            qp_circle(lcd, x + key_width - radius - 1, y + radius, radius, 128, 128, 128, true);
            qp_circle(lcd, x + radius, y + key_height - radius - 1, radius, 128, 128, 128, true);
            qp_circle(lcd, x + key_width - radius - 1, y + key_height - radius - 1, radius, 128, 128, 128, true);

            // Inner black fill (with smaller radius for border effect)
            const uint8_t inner_radius = 4;
            qp_rect(lcd, x + inner_radius + 2, y + 2, x + key_width - inner_radius - 3, y + key_height - 3, 0, 0, 0, true);
            qp_rect(lcd, x + 2, y + inner_radius + 2, x + inner_radius + 1, y + key_height - inner_radius - 3, 0, 0, 0, true);
            qp_rect(lcd, x + key_width - inner_radius - 2, y + inner_radius + 2, x + key_width - 3, y + key_height - inner_radius - 3, 0, 0, 0, true);

            qp_circle(lcd, x + inner_radius + 2, y + inner_radius + 2, inner_radius, 0, 0, 0, true);
            qp_circle(lcd, x + key_width - inner_radius - 3, y + inner_radius + 2, inner_radius, 0, 0, 0, true);
            qp_circle(lcd, x + inner_radius + 2, y + key_height - inner_radius - 3, inner_radius, 0, 0, 0, true);
            qp_circle(lcd, x + key_width - inner_radius - 3, y + key_height - inner_radius - 3, inner_radius, 0, 0, 0, true);

            // Get keycode for this position
            uint16_t keycode = keymap_key_to_keycode(layer, (keypos_t){col, row});

            // Convert keycode to readable string
            char key_text[8] = "";

            if (keycode >= KC_A && keycode <= KC_Z) {
                snprintf(key_text, sizeof(key_text), "%c", 'A' + (keycode - KC_A));
            } else if (keycode >= KC_1 && keycode <= KC_0) {
                if (keycode == KC_0) {
                    snprintf(key_text, sizeof(key_text), "0");
                } else {
                    snprintf(key_text, sizeof(key_text), "%d", keycode - KC_1 + 1);
                }
            } else if (keycode == KC_PLUS) {
                snprintf(key_text, sizeof(key_text), "+");
            } else if (keycode == KC_MINUS) {
                snprintf(key_text, sizeof(key_text), "-");
            } else if (keycode == KC_ESC) {
                snprintf(key_text, sizeof(key_text), "ESC");
            } else if (keycode == KC_TAB) {
                snprintf(key_text, sizeof(key_text), "TAB");
            } else if (keycode == KC_BSPC) {
                snprintf(key_text, sizeof(key_text), "BSPC");
            } else if (keycode >= KC_F13 && keycode <= KC_F24) {
                snprintf(key_text, sizeof(key_text), "F%d", 13 + (keycode - KC_F13));
            } else if (keycode == QK_BOOT) {
                snprintf(key_text, sizeof(key_text), "BOOT");
            } else if (keycode == KC_TRNS) {
                snprintf(key_text, sizeof(key_text), "---");
            } else if (keycode >= QK_TOGGLE_LAYER && keycode <= QK_TOGGLE_LAYER_MAX) {
                uint8_t target_layer = keycode - QK_TOGGLE_LAYER;
                snprintf(key_text, sizeof(key_text), "TG%d", target_layer);
            } else if (keycode >= QK_MOMENTARY && keycode <= QK_MOMENTARY_MAX) {
                uint8_t target_layer = keycode - QK_MOMENTARY;
                snprintf(key_text, sizeof(key_text), "MO%d", target_layer);
            } else if (keycode >= QK_TO && keycode <= QK_TO_MAX) {
                uint8_t target_layer = keycode - QK_TO;
                snprintf(key_text, sizeof(key_text), "TO%d", target_layer);
            } else {
                snprintf(key_text, sizeof(key_text), "?");
            }

            // Draw key label centered
            int16_t text_width = qp_textwidth(font, key_text);
            uint8_t text_x     = x + (key_width - text_width) / 2;
            uint8_t text_y     = y + (key_height - font->line_height) / 2;
            qp_drawtext_recolor(lcd, text_x, text_y, font, key_text, 255, 255, 255, 0, 0, 0);
        }
    }

    qp_flush(lcd);
}

void housekeeping_task_kb(void) {
    uint8_t current_layer = get_highest_layer(layer_state);

    if (current_layer != last_layer) {
        last_layer = current_layer;
        draw_key_grid(current_layer);
    }

    housekeeping_task_user();
}
