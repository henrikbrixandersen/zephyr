/*
 * SPDX-FileCopyrightText: Copyright (c) 2021-2026 Henrik Brix Andersen <henrik@brixandersen.dk>
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file
 * @brief Public API for CANopen (EN 50325-4) (CiA301)
 *
 * CANopen is a communication protocol stack and device profile specification.
 */

#ifndef ZEPHYR_INCLUDE_CANBUS_CANOPEN_H_
#define ZEPHYR_INCLUDE_CANBUS_CANOPEN_H_

/**
 * @brief CANopen
 * @defgroup canopen CANopen
 * @ingroup connectivity
 * @{
 */

#include <string.h>

#include <zephyr/canbus/canopen/indicators.h>
#include <zephyr/canbus/canopen/nmt.h>
#include <zephyr/canbus/canopen/od.h>
#include <zephyr/canbus/canopen/sdo.h>
#include <zephyr/drivers/can.h>
#include <zephyr/drivers/led.h>
#include <zephyr/kernel/dedicated_workq.h>
#include <zephyr/sys/atomic.h>
#include <zephyr/sys/util.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @cond INTERNAL_HIDDEN */
K_DEDICATED_WORK_QUEUE_DECLARE(canopen, CANOPEN);
/** @endcond */

/**
 * @name CANopen protocol initialization
 * @{
 */

/**
 * @brief CANopen protocol structure.
 */
struct canopen {
	/** Internal status flags. */
	atomic_t flags;
	/** Internal lock. */
	struct k_sem lock;
	/** Pointer to the object dictionary. */
	const struct canopen_od *od;
	/** Network Management (NMT) server object. */
	struct canopen_nmt_srv nmt_srv;
	/** Array of Service Data Object (SDO) objects. */
	struct canopen_sdo_srv sdo_servers[CONFIG_CANOPEN_SDO_SERVER_MAX_INSTANCES];
#if defined(CONFIG_CANOPEN_INDICATORS) || defined(__DOXYGEN__)
	/** Pointer to the CANopen indicators or NULL. @kconfig_dep{CONFIG_CANOPEN_INDICATORS} */
	struct canopen_indicators *indicators;
#endif /* CONFIG_CANOPEN_INDICATORS */
};

/**
 * @brief Initialise the CANopen protocol stack
 *
 * Initialise the CANopen protocol stack.
 *
 * @param co Pointer to the CANopen protocol structure.
 * @param od Pointer to the CANopen object dictionary.
 * @param can Pointer to the device structure for the CAN driver instance.
 * @param node_id CANopen node-ID.
 * @return 0 on success, negative errno value on failure.
 */
int canopen_init(struct canopen *co, const struct canopen_od *od, const struct device *can,
		 uint8_t node_id);

/**
 * @brief Enable the CANopen protocol stack
 *
 * Enable the CANopen protocol stack. This will start the NMT finite-state automaton (FSA) and start
 * processing CANopen SDO writes.
 *
 * @param co Pointer to the CANopen protocol structure.
 * @return 0 on success, negative errno value on failure.
 */
int canopen_enable(struct canopen *co);

/**
 * @brief Disable the CANopen protocol stack
 *
 * Disable the CANopen protocol stack. This will stop processing CANopen SDO writes and stop the NMT
 * finite-state automaton (FSA).
 *
 * @param co Pointer to the CANopen protocol structure.
 * @return 0 on success, negative errno value on failure.
 */
int canopen_disable(struct canopen *co);

/**
 * @brief Set CANopen indicators for the CANopen protocol stack
 *
 * Set the CANopen indicators used for this instance of the CANopen stack.
 *
 * @kconfig_dep{CONFIG_CANOPEN_INDICATORS}
 *
 * @param co Pointer to the CANopen protocol structure.
 * @param indicators Pointer to the CANopen indicators or NULL.
 * @return 0 on success, negative errno value on failure.
 */
int canopen_set_indicators(struct canopen *co, struct canopen_indicators *indicators);

/**
 * @}
 */

/**
 * @name CANopen protocol utilities
 * @{
 */

/**
 * @brief Minimum allowed value for a CANopen node-ID
 */
#define CANOPEN_NODE_ID_MIN 1

/**
 * @brief Maximum allowed value for a CANopen node-ID
 */
#define CANOPEN_NODE_ID_MAX 127

/**
 * @brief CANopen COB-ID frame bit
 */
#define CANOPEN_COB_ID_FRAME BIT(29)

/**
 * @brief Fill in a @a struct can_filter to match a given CANopen COB-ID.
 *
 * @param cob_id CANopen COB-ID.
 * @param filter CAN RX filter.
 */
static inline void canopen_cob_id_to_can_filter(uint32_t cob_id, struct can_filter *filter)
{
	uint32_t mask = CAN_STD_ID_MASK;

	memset(filter, 0, sizeof(*filter));

	if ((cob_id & CANOPEN_COB_ID_FRAME) != 0U) {
		mask = CAN_EXT_ID_MASK;
		filter->flags = CAN_FILTER_IDE;
	}

	filter->id = cob_id & mask;
	filter->mask = mask;
}

/**
 * @}
 */

#ifdef __cplusplus
}
#endif

/**
 * @}
 */

#endif /* ZEPHYR_INCLUDE_CANBUS_CANOPEN_H_ */
