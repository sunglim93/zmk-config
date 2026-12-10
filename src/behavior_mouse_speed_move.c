#define DT_DRV_COMPAT zmk_behavior_mouse_speed_move

#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <zephyr/sys/util.h>
#include <zephyr/kernel.h>

#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <dt-bindings/zmk/pointing.h>

#include "behavior_mouse_speed.h"

struct behavior_mouse_speed_move_data {
    struct k_work_delayable work;
    const struct device *dev;
    int16_t x;
    int16_t y;
    int32_t x_remainder;
    int32_t y_remainder;
};

struct behavior_mouse_speed_move_config {
    int16_t x_code;
    int16_t y_code;
    uint8_t trigger_period_ms;
};

static int16_t scaled_speed(int16_t speed) {
    return zmk_mouse_speed_is_reduced() ? speed / 4 : speed;
}

static int16_t movement_per_tick(int16_t speed, uint8_t period_ms, int32_t *remainder) {
    int32_t movement = ((int32_t)speed * period_ms) + *remainder;
    int32_t whole_movement = movement / 1000;

    *remainder = movement - (whole_movement * 1000);
    return CLAMP(whole_movement, INT16_MIN, INT16_MAX);
}

static void mouse_speed_move_work(struct k_work *work) {
    struct k_work_delayable *delayable = k_work_delayable_from_work(work);
    struct behavior_mouse_speed_move_data *data =
        CONTAINER_OF(delayable, struct behavior_mouse_speed_move_data, work);
    const struct behavior_mouse_speed_move_config *config = data->dev->config;

    int16_t x_speed = scaled_speed(data->x);
    int16_t y_speed = scaled_speed(data->y);
    int16_t x = movement_per_tick(x_speed, config->trigger_period_ms, &data->x_remainder);
    int16_t y = movement_per_tick(y_speed, config->trigger_period_ms, &data->y_remainder);
    bool have_x = x != 0;
    bool have_y = y != 0;

    if (have_x) {
        input_report_rel(data->dev, config->x_code, x, !have_y, K_NO_WAIT);
    }
    if (have_y) {
        input_report_rel(data->dev, config->y_code, y, true, K_NO_WAIT);
    }

    if (have_x || have_y) {
        k_work_schedule(&data->work, K_MSEC(config->trigger_period_ms));
    }
}

static int adjust_mouse_speed(const struct device *dev,
                              struct zmk_behavior_binding *binding, bool pressed) {
    struct behavior_mouse_speed_move_data *data = dev->data;
    int16_t x = MOVE_X_DECODE(binding->param1);
    int16_t y = MOVE_Y_DECODE(binding->param1);

    if (!pressed) {
        x = -x;
        y = -y;
    }

    data->x += x;
    data->y += y;

    if (data->x == 0 && data->y == 0) {
        data->x_remainder = 0;
        data->y_remainder = 0;
        k_work_cancel_delayable(&data->work);
    } else {
        k_work_schedule(&data->work, K_NO_WAIT);
    }

    return 0;
}

static int on_binding_pressed(struct zmk_behavior_binding *binding,
                              struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    return adjust_mouse_speed(dev, binding, true);
}

static int on_binding_released(struct zmk_behavior_binding *binding,
                               struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    return adjust_mouse_speed(dev, binding, false);
}

static const struct behavior_driver_api behavior_mouse_speed_move_driver_api = {
    .binding_pressed = on_binding_pressed,
    .binding_released = on_binding_released,
    .locality = BEHAVIOR_LOCALITY_CENTRAL,
};

static struct behavior_mouse_speed_move_data behavior_mouse_speed_move_data_0;

static const struct behavior_mouse_speed_move_config behavior_mouse_speed_move_config_0 = {
    .x_code = DT_INST_PROP(0, x_input_code),
    .y_code = DT_INST_PROP(0, y_input_code),
    .trigger_period_ms = DT_INST_PROP_OR(0, trigger_period_ms, 16),
};

static int behavior_mouse_speed_move_init(const struct device *dev) {
    struct behavior_mouse_speed_move_data *data = dev->data;
    data->dev = dev;
    k_work_init_delayable(&data->work, mouse_speed_move_work);
    return 0;
}

BEHAVIOR_DT_INST_DEFINE(0, behavior_mouse_speed_move_init, NULL,
                        &behavior_mouse_speed_move_data_0,
                        &behavior_mouse_speed_move_config_0, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &behavior_mouse_speed_move_driver_api)
