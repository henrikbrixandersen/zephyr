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
#include <zephyr/sys/atomic.h>

LOG_MODULE_REGISTER(canopen, CONFIG_CANOPEN_LOG_LEVEL);

enum {
	CANOPEN_FLAGS_ENABLED,
};

K_DEDICATED_WORK_QUEUE_DEFINE(canopen, CANOPEN);

#ifdef CONFIG_CANOPEN_INDICATORS
int canopen_set_indicators(struct canopen *co, struct canopen_indicators *indicators)
{
	int err = 0;

	k_sem_take(&co->lock, K_FOREVER);

	if (atomic_test_bit(&co->flags, CANOPEN_FLAGS_ENABLED)) {
		LOG_WRN("failed to set indicators, CANopen already enabled");
		err = -EBUSY;
		goto unlock;
	}

	co->indicators = indicators;

	/* TODO: register callbacks */

unlock:
	k_sem_give(&co->lock);

	return err;
}
#endif /* CONFIG_CANOPEN_INDICATORS */

int canopen_enable(struct canopen *co)
{
	int err = 0;

	k_sem_take(&co->lock, K_FOREVER);

	if (atomic_test_and_set_bit(&co->flags, CANOPEN_FLAGS_ENABLED)) {
		LOG_WRN("CANopen already enabled");
		err = -EALREADY;
		goto unlock;
	}

#ifdef CONFIG_CANOPEN_INDICATORS
	if (co->indicators != NULL) {
		err = canopen_indicators_enable(co->indicators);
		if (err != 0) {
			LOG_ERR("failed to enable indicators (err %d)", err);
			goto disable_and_unlock;
		}
	}
#endif /* CONFIG_CANOPEN_INDICATORS */

	err = canopen_nmt_srv_enable(&co->nmt_srv);
	if (err != 0) {
		LOG_ERR("failed to enable NMT server (err %d)", err);
		goto disable_and_unlock;
	}

disable_and_unlock:
	if (err != 0) {
		atomic_clear_bit(&co->flags, CANOPEN_FLAGS_ENABLED);
	}

unlock:
	k_sem_give(&co->lock);

	return err;
}

int canopen_disable(struct canopen *co)
{
	int err = 0;

	k_sem_take(&co->lock, K_FOREVER);

	if (!atomic_test_and_clear_bit(&co->flags, CANOPEN_FLAGS_ENABLED)) {
		LOG_WRN("CANopen already disabled");
		err = -EALREADY;
		goto unlock;
	}

#ifdef CONFIG_CANOPEN_INDICATORS
	if (co->indicators != NULL) {
		err = canopen_indicators_disable(co->indicators);
		if (err != 0) {
			LOG_ERR("failed to disable indicators (err %d)", err);
		}
	}
#endif /* CONFIG_CANOPEN_INDICATORS */

	err = canopen_nmt_srv_disable(&co->nmt_srv);
	if (err != 0) {
		LOG_ERR("failed to disable NMT server (err %d)", err);
	}

unlock:
	k_sem_give(&co->lock);

	return err;
}

int canopen_init(struct canopen *co, const struct canopen_od *od, const struct device *can,
		 uint8_t node_id)
{
	int err;

	__ASSERT_NO_MSG(co != NULL);
	__ASSERT_NO_MSG(od != NULL);
	__ASSERT_NO_MSG(can != NULL);

	memset(co, 0, sizeof(*co));

	k_sem_init(&co->lock, 1, 1);
	co->flags = ATOMIC_INIT(0);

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
