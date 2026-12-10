/*
 * SPDX-FileCopyrightText: Copyright (c) 2025-2026 Henrik Brix Andersen <henrik@brixandersen.dk>
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/canbus/canopen.h>
#include <zephyr/canbus/canopen/nmt.h>
#include <zephyr/canbus/canopen/sdo.h>
#include <zephyr/device.h>
#include <zephyr/drivers/led.h>
#include <zephyr/kernel.h>
#include <zephyr/kernel/dedicated_workq.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/__assert.h>

LOG_MODULE_REGISTER(canopen, CONFIG_CANOPEN_LOG_LEVEL);

K_DEDICATED_WORK_QUEUE_DEFINE(canopen, CANOPEN);

int canopen_init(struct canopen *co, const struct canopen_od *od, const struct device *can,
		 uint8_t node_id)
{
	int err;

	__ASSERT_NO_MSG(co != NULL);
	__ASSERT_NO_MSG(od != NULL);
	__ASSERT_NO_MSG(can != NULL);

	if (!device_is_ready(can)) {
		LOG_ERR_DEVICE_NOT_READY(can);
		return -ENODEV;
	}

	co->od = od;

	err = canopen_nmt_srv_init(&co->nmt_srv, can, node_id);
	if (err != 0) {
		LOG_ERR("failed to initialize CANopen NMT FSA (err %d)", err);
		return err;
	}

	for (int i = 0; i < ARRAY_SIZE(co->sdo_servers); i++) {
		uint8_t sdo_number = i + 1U;

		/* TODO: handle unsupported SDO servers gracefully */
		err = canopen_sdo_srv_init(&co->sdo_servers[i], can, sdo_number);
		if (err != 0) {
			LOG_ERR("failed to initialize CANopen SDO server %d (err %d)", sdo_number,
				err);
			return err;
		}
	}

	return 0;
}

int canopen_enable(struct canopen *co)
{
	return canopen_nmt_srv_enable(&co->nmt_srv);
}

int canopen_disable(struct canopen *co)
{
	/* TODO */
}
