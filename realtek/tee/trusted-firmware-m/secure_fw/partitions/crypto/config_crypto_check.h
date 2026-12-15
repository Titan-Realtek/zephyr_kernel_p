/*
 * Copyright (c) 2022, Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

#ifndef __CONFIG_PARTITION_CRYPTO_H__
#define __CONFIG_PARTITION_CRYPTO_H__

#include "config_tfm.h"

/* Check invalid configs. */
#if CRYPTO_NV_SEED && defined(CRYPTO_HW_ACCELERATOR)
#error "Invalid config: CRYPTO_NV_SEED AND CRYPTO_HW_ACCELERATOR!"
#endif

/* CRYPTO_EXT_RNG checks backported from TF-M 2.1.4: an external RNG
 * (platform mbedtls_hardware_poll()) is a valid entropy source on its own. */
#if CRYPTO_NV_SEED && CRYPTO_EXT_RNG
#error "Invalid config: CRYPTO_NV_SEED AND CRYPTO_EXT_RNG!"
#endif

#if (!CRYPTO_NV_SEED) && (!CRYPTO_EXT_RNG) && (!defined(CRYPTO_HW_ACCELERATOR))
#error "Invalid config: NOT CRYPTO_NV_SEED AND NOT CRYPTO_EXT_RNG AND NOT CRYPTO_HW_ACCELERATOR!"
#endif

#endif /* __CONFIG_PARTITION_CRYPTO_H__ */
