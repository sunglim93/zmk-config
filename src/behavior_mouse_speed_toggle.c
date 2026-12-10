#define DT_DRV_COMPAT zmk_behavior_mouse_speed_toggle

#include <zephyr/device.h>

#include <drivers/behavior.h>
#include <zmk/behavior.h>

#include "behavior_mouse_speed.h"

static bool reduced_speed;

bool zmk_mouse_speed_is_reduced(void) {
    return reduced_speed;
}

void zmk_mouse_speed_toggle(void) {
    reduced_speed = !reduced_speed;
}

static int on_binding_pressed(struct zmk_behavior_binding *binding,
                              struct zmk_behavior_binding_event event) {
    zmk_mouse_speed_toggle();
    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_binding_released(struct zmk_behavior_binding *binding,
                               struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_mouse_speed_toggle_driver_api = {
    .binding_pressed = on_binding_pressed,
    .binding_released = on_binding_released,
    .locality = BEHAVIOR_LOCALITY_CENTRAL,
};

#define MS_TOGGLE_INST(n)                                                                        \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, NULL, POST_KERNEL,                              \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,                                \
                            &behavior_mouse_speed_toggle_driver_api)

DT_INST_FOREACH_STATUS_OKAY(MS_TOGGLE_INST)
