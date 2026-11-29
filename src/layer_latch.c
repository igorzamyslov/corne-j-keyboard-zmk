/*
 * Copyright (c) 2025 The ZMK Contributors
 * SPDX-License-Identifier: MIT
 *
 * &latch LAYER: switch to LAYER until the thumb key that is held right now is
 * released. Tap it while holding a layer thumb (e.g. hold Space for nav, tap
 * the key left of A) and LAYER replaces the thumb's layer; let go of the thumb
 * and you are back on the base layer. The latch key itself is only tapped.
 *
 * The thumb's own layer is switched off, so LAYER works even when it sits
 * below it in the keymap (numbers -> nav on the right half).
 */

#define DT_DRV_COMPAT zmk_behavior_layer_latch

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/keymap.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

/* Key positions of the six thumb keys (left 42-44, right 45-47). */
#define THUMB_MASK (BIT64(42) | BIT64(43) | BIT64(44) | BIT64(45) | BIT64(46) | BIT64(47))

static uint64_t pressed_positions;
/* Thumb keys still held from when the latch was set; 0 = no latch active. */
static uint64_t latch_thumbs;
static zmk_keymap_layer_id_t latched_layer;

static int latch_pressed(struct zmk_behavior_binding *binding,
                         struct zmk_behavior_binding_event event) {
    uint64_t thumbs = pressed_positions & THUMB_MASK;
    if (thumbs == 0) {
        /* No thumb held, so nothing would end the latch; do nothing. */
        return ZMK_BEHAVIOR_OPAQUE;
    }

    zmk_keymap_layer_index_t parent_idx = zmk_keymap_highest_layer_active();
    zmk_keymap_layer_id_t parent = zmk_keymap_layer_index_to_id(parent_idx);

    if (latch_thumbs != 0 && latched_layer != binding->param1) {
        zmk_keymap_layer_deactivate(latched_layer);
    }
    latch_thumbs = thumbs;
    latched_layer = binding->param1;

    LOG_DBG("latch layer %d (was %d) until thumbs 0x%llx are released", latched_layer, parent,
            latch_thumbs);
    if (parent != latched_layer && parent != zmk_keymap_layer_default()) {
        zmk_keymap_layer_deactivate(parent);
    }
    zmk_keymap_layer_activate(latched_layer);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int latch_released(struct zmk_behavior_binding *binding,
                          struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_layer_latch_driver_api = {
    .binding_pressed = latch_pressed,
    .binding_released = latch_released,
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL, CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &behavior_layer_latch_driver_api);

static int layer_latch_listener(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *ev = as_zmk_position_state_changed(eh);
    if (ev == NULL || ev->position >= 64) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    if (ev->state) {
        pressed_positions |= BIT64(ev->position);
        return ZMK_EV_EVENT_BUBBLE;
    }

    pressed_positions &= ~BIT64(ev->position);
    if (latch_thumbs & BIT64(ev->position)) {
        latch_thumbs &= ~BIT64(ev->position);
        if (latch_thumbs == 0) {
            LOG_DBG("thumb released, leaving latched layer %d", latched_layer);
            zmk_keymap_layer_deactivate(latched_layer);
        }
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(layer_latch, layer_latch_listener);
ZMK_SUBSCRIPTION(layer_latch, zmk_position_state_changed);

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
