/*
 * Copyright (c) 2027 Realtek Semiconductor Corp. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://apache.org
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef ZEPHYR_INCLUDE_INPUT_RTS5918_PWRBTN_H_
#define ZEPHYR_INCLUDE_INPUT_RTS5918_PWRBTN_H_

#include <errno.h>

#include <zephyr/device.h>

/**
 * @brief Power Button Interface
 * @defgroup pwrbtn_interface Power Button Interface
 * @ingroup io_interfaces
 * @{
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @typedef rts5918_pwrbtn_press_cb_t
 * @brief Power button callback while the power button is pressed.
 * @param[in] arg power button device
 */
typedef int (*rts5918_pwrbtn_press_cb_t)(const void *arg);

/**
 * @typedef rts5918_pwrbtn_timeout_cb_t
 * @brief Power button callback while the WDT timer is reached.
 * @param[in] arg power button device
 */
typedef int (*rts5918_pwrbtn_timeout_cb_t)(const void *arg);

/**
 * @typedef rts5918_pwrbtn_api_register_press_handler_t
 * @brief API template to register power button press handler.
 * 
 * @see rts5918_pwrbtn_register_press_handler
 */
typedef int (*rts5918_pwrbtn_api_register_press_handler_t)(const struct device *dev, const rts5918_pwrbtn_press_cb_t handler);

/**
 * @typedef rts5918_pwrbtn_api_register_timeout_handler_t
 * @brief API template to register power button timeout handler.
 * 
 * @see rts5918_pwrbtn_register_timeout_handler
 */
typedef int (*rts5918_pwrbtn_api_register_timeout_handler_t)(const struct device *dev, const rts5918_pwrbtn_timeout_cb_t handler);

/**
 * @typedef rts5918_pwrbtn_api_enable_press_nvic_t
 * @brief API template to enable power button press NVIC function.
 * 
 * @see rts5918_pwrbtn_enable_press_nvic
 */
typedef int (*rts5918_pwrbtn_api_enable_press_nvic_t)(const struct device *dev);

/**
 * @typedef rts5918_pwrbtn_api_disable_press_nvic_t
 * @brief API template to disable power button press NVIC function.
 * 
 * @see rts5918_pwrbtn_disable_press_nvic
 */
typedef int (*rts5918_pwrbtn_api_disable_press_nvic_t)(const struct device *dev);

/**
 * @typedef rts5918_pwrbtn_api_read_button_status_t
 * @brief API template to read button status.
 * 
 * @see rts5918_pwrbtn_read_button_status
 */
typedef int (*rts5918_pwrbtn_api_read_button_status_t)(const struct device *dev, bool* status);

__subsystem struct rts5918_pwrbtn_driver_api {
    rts5918_pwrbtn_api_register_press_handler_t register_press_handler;
    rts5918_pwrbtn_api_register_timeout_handler_t register_timeout_handler;
    rts5918_pwrbtn_api_enable_press_nvic_t enable_press_nvic;
    rts5918_pwrbtn_api_disable_press_nvic_t disable_press_nvic;
    rts5918_pwrbtn_api_read_button_status_t read_button_status;
};

/**
 * @brief Register press handler
 *
 * Register power button press callback function to the power button device. The 
 * old press callback is replaced by the new one.
 *
 * @param[in] dev power button device
 * @param[in] handler power button press handler
 * @return 0 if the handler is registered successfully.
 */
__syscall int rts5918_pwrbtn_register_press_handler(const struct device *dev, const rts5918_pwrbtn_press_cb_t handler);

static inline int z_impl_rts5918_pwrbtn_register_press_handler(const struct device *dev, const rts5918_pwrbtn_press_cb_t handler)
{
    const struct rts5918_pwrbtn_driver_api *api =
        (const struct rts5918_pwrbtn_driver_api *)dev->api;

    if (!api->register_press_handler) {
        return -ENOTSUP;
    }

    return api->register_press_handler(dev, handler);
}

/**
 * @brief Register timeout handler
 *
 * Register power button watchdog timer timeout callback function to the power button device. 
 * The old press callback is replaced by the new one.
 *
 * @param[in] dev power button device
 * @param[in] handler power button timeout handler
 * @return 0 if the watchdog timer timeout handler is registered successfully.
 */
__syscall int rts5918_pwrbtn_register_timeout_handler(const struct device *dev, const rts5918_pwrbtn_timeout_cb_t handler);

static inline int z_impl_rts5918_pwrbtn_register_timeout_handler(const struct device *dev, const rts5918_pwrbtn_timeout_cb_t handler)
{
    const struct rts5918_pwrbtn_driver_api *api =
        (const struct rts5918_pwrbtn_driver_api *)dev->api;

    if (!api->register_timeout_handler) {
        return -ENOTSUP;
    }

    return api->register_timeout_handler(dev, handler);
}

/**
 * @brief Enable press NVIC
 *
 * Clear pending press NVIC and then enable press NVIC.
 *
 * @param[in] dev power button device
 * @return 0 if press NVIC is enabled successfully.
 */
__syscall int rts5918_pwrbtn_enable_press_nvic(const struct device *dev);

static inline int z_impl_rts5918_pwrbtn_enable_press_nvic(const struct device *dev)
{
    const struct rts5918_pwrbtn_driver_api *api =
        (const struct rts5918_pwrbtn_driver_api *)dev->api;

    if (!api->enable_press_nvic) {
        return -ENOTSUP;
    }

    return api->enable_press_nvic(dev);
}

/**
 * @brief Disable press NVIC
 *
 * Clear pending press NVIC and then disable press NVIC.
 *
 * @param[in] dev power button device
 * @return 0 if press NVIC is disabled successfully.
 */
__syscall int rts5918_pwrbtn_disable_press_nvic(const struct device *dev);

static inline int z_impl_rts5918_pwrbtn_disable_press_nvic(const struct device *dev)
{
    const struct rts5918_pwrbtn_driver_api *api =
        (const struct rts5918_pwrbtn_driver_api *)dev->api;

    if (!api->disable_press_nvic) {
        return -ENOTSUP;
    }

    return api->disable_press_nvic(dev);
}

/**
 * @brief Read power button status
 *
 * @param[in] dev power button device
 * @param[out] status press status: 1 is released; 0 is pressed 
 * @return 0 if get button status successfully.
 */
__syscall int rts5918_pwrbtn_read_button_status(const struct device *dev, bool* status);

static inline int z_impl_rts5918_pwrbtn_read_button_status(const struct device *dev, bool* status)
{
    const struct rts5918_pwrbtn_driver_api *api =
        (const struct rts5918_pwrbtn_driver_api *)dev->api;

    if (!api->read_button_status) {
        return -ENOTSUP;
    }

    return api->read_button_status(dev, status);
}

#ifdef __cplusplus
}
#endif

/**
 * @}
 */

#include <zephyr/syscalls/input_rts5918_pwrbtn.h>

#endif /* ZEPHYR_INCLUDE_INPUT_RTS5918_PWRBTN_H_ */