#include QMK_KEYBOARD_H

#if defined(ENCODER_MAP_ENABLE)

enum layer_names { BASE = 0, MEDIA = 6, NAV = 4, MOUSE = 5, SYM = 8, NUM = 7, FUN = 9 };
// clang-format off
const uint16_t PROGMEM encoder_map[][NUM_ENCODERS][2] = {
    [BASE]  = {ENCODER_CCW_CW(KC_PGUP, KC_PGDN), ENCODER_CCW_CW(KC_PGUP, KC_PGDN)},    // Mouse wheel scroll
    [MEDIA] = {ENCODER_CCW_CW(KC_MEDIA_PREV_TRACK, KC_MEDIA_NEXT_TRACK), ENCODER_CCW_CW(KC_MEDIA_PREV_TRACK, KC_MEDIA_NEXT_TRACK)}, // Track prev/next
    [NAV]   = {ENCODER_CCW_CW(KC_HOME, KC_END), ENCODER_CCW_CW(KC_HOME, KC_END)},              // Start/End of line
    [MOUSE] = {ENCODER_CCW_CW(MS_WHLL, MS_WHLR), ENCODER_CCW_CW(MS_WHLL, MS_WHLR)}, // Horizontal scroll
    [SYM]   = {ENCODER_CCW_CW(LCTL(KC_Z), LCTL(KC_Y)), ENCODER_CCW_CW(LCTL(KC_Z), LCTL(KC_Y))},      // Undo/Redo
    [NUM]   = {ENCODER_CCW_CW(KC_VOLD, KC_VOLU), ENCODER_CCW_CW(KC_VOLD, KC_VOLU)},            // Volume control
    [FUN]   = {ENCODER_CCW_CW(LCTL(KC_MINUS), LCTL(KC_PLUS)), ENCODER_CCW_CW(LCTL(KC_MINUS), LCTL(KC_PLUS))}, // Zoom in/out
};
#endif
// clang-format on

// Chordal Hold handedness. QMK's geometry guess marks the x=5 column '*' and
// labels the left thumbs (x=5,6) as 'R', which lets right-hand rolls misfire and
// breaks thumb layer-holds. Override it: alphas are L/R by hand; every thumb,
// extra key, and the encoder is '*' (exempt) so layer-holds work in any chord.
// clang-format off
const char chordal_hold_layout[MATRIX_ROWS][MATRIX_COLS] PROGMEM = LAYOUT(
    'L', 'L', 'L', 'L', 'L',   'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L',   'R', 'R', 'R', 'R', 'R',
    'L', 'L', 'L', 'L', 'L',   'R', 'R', 'R', 'R', 'R',
                '*', '*', '*',   '*', '*', '*',
                  '*', '*',   '*', '*',
                       '*'
);
// clang-format on

#define SAFE_BRIGHTNESS 180 // Reduce from 255 to help with power management

enum custom_keycodes {
    EMAIL = SAFE_RANGE,
};

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        case EMAIL:
            if (record->event.pressed) {
                SEND_STRING("thomas.becker00@gmail.com");
            }
            break;
    }
    return true;
}

// Scoped Flow Tap. Unscoped Flow Tap force-taps Shift/ALT pressed mid-flow, so
// mid-word capitals come out as the Shift key's tap letter ("I" -> "ti",
// "?" -> "t/"). Exempt the two mods fired fast on purpose — Shift (T/N) and
// ALT (R/I, macOS Option umlauts) — and keep Flow Tap for CTRL (S/E) and
// GUI (A/O). COLEMAKDHK uses the L-variants on both hands.
uint16_t get_flow_tap_term(uint16_t keycode, keyrecord_t *record, uint16_t prev_keycode) {
    switch (keycode) {
        case LSFT_T(KC_T):
        case LSFT_T(KC_N):
        case LALT_T(KC_R):
        case LALT_T(KC_I):
            return 0;
    }
    if (is_flow_tap_key(keycode) && is_flow_tap_key(prev_keycode)) {
        return FLOW_TAP_TERM;
    }
    return 0;
}

bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    uint8_t layer = get_highest_layer(layer_state | default_layer_state);

    if (!rgb_matrix_is_enabled()) {
        rgb_matrix_enable_noeeprom();
        rgb_matrix_sethsv_noeeprom(0, 255, SAFE_BRIGHTNESS);
    }

    // Reset brightness if it changes
    static uint8_t last_val    = SAFE_BRIGHTNESS;
    uint8_t        current_val = rgb_matrix_get_val();
    if (current_val != last_val) {
        rgb_matrix_sethsv_noeeprom(0, 255, SAFE_BRIGHTNESS);
        last_val = SAFE_BRIGHTNESS;
    }

    // Set colors for all LEDs based on current layer
    for (uint8_t i = led_min; i < led_max; i++) {
        switch (layer) {
            case NUM:
                if (i == 3 || (i >= 6 && i <= 8) || (i >= 11 && i <= 13) || (i >= 16 && i <= 18)) {
                    rgb_matrix_set_color(i, 255, 0, 255); // Bright magenta for number keys
                } else {
                    rgb_matrix_set_color(i, 0, 0, 255); // Blue for other keys
                }
                break;
            case BASE:
                rgb_matrix_set_color(i, 0, 255, 0); // Green
                break;
            case MEDIA:
                rgb_matrix_set_color(i, 255, 0, 0); // Red
                break;
            case NAV:
                if ((i >= 30 && i <= 33)) {
                    rgb_matrix_set_color(i, 0, 255, 0); // green for arrow keys
                } else {
                    rgb_matrix_set_color(i, 0, 96, 255); // Cyan for other keys
                }
                break;
            case MOUSE:
                rgb_matrix_set_color(i, 128, 0, 128); // Purple
                break;
            case SYM:
                rgb_matrix_set_color(i, 255, 128, 0); // Orange
                break;
            case FUN:
                rgb_matrix_set_color(i, 255, 255, 0); // Yellow
                break;
            default:
                rgb_matrix_set_color(i, 50, 50, 50); // Dim white for unknown layers
                break;
        }
    }

    return true;
}

bool rgb_matrix_indicators_user(void) {
    return true; // Let the normal RGB processing continue
}

void keyboard_post_init_user(void) {
#ifdef COSMOTYL_DEBUG
    debug_enable   = true;
    debug_matrix   = true;
    debug_keyboard = true;
    debug_mouse    = true;
#endif

    // Initialize RGB Matrix with maximum brightness
    rgb_matrix_disable_noeeprom(); // First disable to ensure clean state
    rgb_matrix_enable_noeeprom();  // Then enable
    rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);
    rgb_matrix_set_flags(LED_FLAG_ALL);
    rgb_matrix_set_speed_noeeprom(0);

    // Set HSV values all at once (hue, saturation, brightness)
    rgb_matrix_sethsv_noeeprom(0, 255, 255);

    // Debug LED configuration
    dprintf("LED Configuration:\n");
    // dprintf("Number of LEDs in config: %d\n", g_led_config.num_leds);
    // dprintf("DRIVER LED COUNT: %d\n", DRIVER_LED_TOTAL);
    dprintf("RGB MATRIX LED COUNT: %d\n", RGB_MATRIX_LED_COUNT);

    // Initialize RGB Matrix with more explicit configuration
    // rgb_matrix_enable_noeeprom();
    // rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);
    // rgb_matrix_sethsv_noeeprom(HSV_BLUE);
    // rgb_matrix_set_speed_noeeprom(0);

    // Set initial color
    // rgb_matrix_set_color_all(0, 255, 0);

    // Debug RGB state
    dprintf("Initial RGB mode: %d\n", rgb_matrix_get_mode());
    dprintf("RGB enabled: %d\n", rgb_matrix_is_enabled());
    dprintf("RGB flags: 0x%08X\n", rgb_matrix_get_flags());

    // Initialize debug output
    print("Keyboard initialized.\n");
}
