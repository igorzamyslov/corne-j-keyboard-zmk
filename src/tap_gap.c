/*
 * Copyright (c) 2025 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 *
 * Key press that pauses after sending its key-down. Used as the tap side of the
 * home-row mods.
 *
 * A hold-tap only knows it was a tap when the key is released. ZMK then sends
 * the tap's key-down and, straight after it, every key that was pressed while
 * the hold-tap was undecided. The host gets e.g. "h" and "e" in the same
 * millisecond; normal apps type both, but some games only take one new key per
 * frame and drop the "h".
 *
 * Hold-tap replays those keys right after this behavior returns, on the same
 * thread, so sleeping here delays them by delay-ms (the key-down already sent
 * goes out on the HID thread meanwhile). Key events from both halves are
 * handled on that thread too, so nothing can overtake the delayed keys; they
 * wait in the event queues (sized up in eyelash_corne_left.conf). Hold-tap
 * itself sleeps on this thread in the same spot when it chains hold-taps.
 */

#define DT_DRV_COMPAT zmk_behavior_tap_gap

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

struct tap_gap_config {
    uint32_t delay_ms;
};

static int on_keymap_binding_pressed(struct zmk_behavior_binding *binding,
                                     struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    const struct tap_gap_config *cfg = dev->config;

    int ret = raise_zmk_keycode_state_changed_from_encoded(binding->param1, true, event.timestamp);
    if (cfg->delay_ms > 0) {
        k_msleep(cfg->delay_ms);
    }
    return ret;
}

static int on_keymap_binding_released(struct zmk_behavior_binding *binding,
                                      struct zmk_behavior_binding_event event) {
    return raise_zmk_keycode_state_changed_from_encoded(binding->param1, false, event.timestamp);
}

static const struct behavior_driver_api behavior_tap_gap_driver_api = {
    .binding_pressed = on_keymap_binding_pressed,
    .binding_released = on_keymap_binding_released,
};

#define TAP_GAP_INST(n)                                                                            \
    static const struct tap_gap_config tap_gap_config_##n = {                                      \
        .delay_ms = DT_INST_PROP(n, delay_ms),                                                     \
    };                                                                                             \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, &tap_gap_config_##n, POST_KERNEL,                 \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &behavior_tap_gap_driver_api);

DT_INST_FOREACH_STATUS_OKAY(TAP_GAP_INST)

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
