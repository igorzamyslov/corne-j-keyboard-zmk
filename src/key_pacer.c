/*
 * Copyright (c) 2025 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 *
 * Keep key presses sent to the host at least CONFIG_KEY_PACER_MS apart.
 *
 * A home-row mod only knows it was a tap when the key is released; ZMK then
 * sends the tap and every key typed meanwhile in the same millisecond. Normal
 * apps type them all, but some games (Duskers) take one new key per frame and
 * drop the rest ("gather" -> "gater").
 *
 * This listener sleeps before a key press that comes too soon after the
 * previous one. Key events from both halves, macros and hold-tap replays are
 * all handled on the system work queue, so later keys wait behind it and the
 * order is kept; queued events wait in the enlarged event queues (see
 * eyelash_corne_left.conf). Releases pass straight through, and so do
 * modifiers and consumer keys (media, volume knob): they are not characters,
 * so they neither wait nor restart the timer.
 *
 * It must run before hid_listener. Subscriptions run in link order and this
 * module's sources are added to the app target before ZMK's own.
 */

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <dt-bindings/zmk/hid_usage_pages.h>

#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/keymap.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

static int64_t last_press_ms = INT64_MIN / 2;

static bool pacing_enabled(void) {
#if CONFIG_KEY_PACER_SKIP_LAYER >= 0
    return !zmk_keymap_layer_active(CONFIG_KEY_PACER_SKIP_LAYER);
#else
    return true;
#endif
}

/* Only keyboard-page keys that type something: not modifiers (0xE0-0xE7),
 * not consumer/media keys. */
static bool is_paced_key(const struct zmk_keycode_state_changed *ev) {
    return ev->usage_page == HID_USAGE_KEY && !(ev->keycode >= 0xE0 && ev->keycode <= 0xE7);
}

static int key_pacer_listener(const zmk_event_t *eh) {
    const struct zmk_keycode_state_changed *ev = as_zmk_keycode_state_changed(eh);
    if (ev == NULL || !ev->state || !is_paced_key(ev)) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    int64_t now = k_uptime_get();
    if (pacing_enabled()) {
        int64_t wait = last_press_ms + CONFIG_KEY_PACER_MS - now;
        if (wait > 0) {
            LOG_DBG("pacing keycode 0x%02X by %lld ms", ev->keycode, wait);
            k_msleep((int32_t)wait);
            now = k_uptime_get();
        }
    }
    last_press_ms = now;

    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(key_pacer, key_pacer_listener);
ZMK_SUBSCRIPTION(key_pacer, zmk_keycode_state_changed);
