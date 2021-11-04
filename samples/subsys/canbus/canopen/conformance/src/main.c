/*
 * SPDX-FileCopyrightText: Copyright (c) 2021-2026 Henrik Brix Andersen <henrik@brixandersen.dk>
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/canbus/canopen.h>
#include <zephyr/drivers/led.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "sample_canopen_leds.h"
#include "objdict.h"

LOG_MODULE_REGISTER(app, CONFIG_CANOPEN_LOG_LEVEL);

struct canopen co;
struct canopen_indicators indicators;
struct canopen_nmt_srv_state_callback cb;

static void state_callback(struct canopen_nmt_srv *srv, struct canopen_nmt_srv_state_callback *cb,
			   enum canopen_nmt_state state, uint8_t node_id)
{
	LOG_INF("NMT state: %s, node-ID: %d", canopen_nmt_state_str(state), node_id);
}

int main(void)
{
	const struct device *can = DEVICE_DT_GET(DT_CHOSEN(zephyr_canbus));
	int err;

	if (!device_is_ready(can)) {
		LOG_ERR_DEVICE_NOT_READY(can);
		return -ENODEV;
	}

	err = canopen_init(&co, &objdict, can, CONFIG_SAMPLE_CANOPEN_NODE_ID);
	if (err != 0) {
		LOG_ERR("failed to initialize the CANopen protocol stack (err %d)", err);
		return err;
	}

	canopen_nmt_srv_init_state_callback(&cb, state_callback);

	err = canopen_nmt_srv_add_state_callback(&co.nmt_srv, &cb);
	if (err != 0) {
		LOG_ERR("failed to add NMT state callback (err %d)", err);
		return err;
	}

	/* TODO: move this to nmt.c */
	err = can_start(can);
	if (err != 0) {
		LOG_ERR("failed to start CAN device (err %d)", err);
		return err;
	}

	if (IS_ENABLED(CONFIG_CANOPEN_INDICATORS)) {
		if (led_is_ready_dt(&sample_red_led) && led_is_ready_dt(&sample_green_led)) {
			err = canopen_indicators_init(&indicators, &sample_red_led,
						      &sample_green_led);
			if (err != 0) {
				LOG_ERR("failed to initialise CANopen indicators (err %d)\n", err);
				return err;
			}

			err = canopen_set_indicators(&co, &indicators);
			if (err != 0) {
				LOG_ERR("failed to set CANopen indicators (err %d)", err);
				return err;
			}
		} else {
			LOG_INF("CANopen indicators not found, skipping");
		}
	}

	err = canopen_enable(&co);
	if (err != 0) {
		LOG_ERR("failed to enable the CANopen protocol stack (err %d)", err);
		return err;
	}

	return 0;
}
