/*
 * Copyright (c) 2026, Realtek. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 */

#ifndef __CONFIG_TFM_TARGET_H__
#define __CONFIG_TFM_TARGET_H__

/*
 * Entropy from the RTS5918 PUFOTP TRNG (rtk_hardware_poll.c) instead of the
 * NV seed. CRYPTO_NV_SEED=0 drops crypto_nv_seed.c (psa_its_get/set), so the
 * build no longer needs TFM_PARTITION_INTERNAL_TRUSTED_STORAGE.
 * Same scheme as CS27 (nuvoton_ec/npck6m9k) and upstream rp2350 / stm.
 */
#define CRYPTO_NV_SEED                         0
#define CRYPTO_EXT_RNG                         1

#endif /* __CONFIG_TFM_TARGET_H__ */
