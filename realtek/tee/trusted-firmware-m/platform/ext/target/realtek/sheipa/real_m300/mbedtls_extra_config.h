/*
 * Copyright (c) 2026, Realtek. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Extra Mbed TLS configuration for RTS5918 (real_m300).
 * Included as MBEDTLS_USER_CONFIG_FILE via TFM_MBEDCRYPTO_PLATFORM_EXTRA_CONFIG_PATH,
 * i.e. after tfm_mbedcrypto_config_default.h.
 */

/*
 * Entropy from the PUFOTP TRNG through mbedtls_hardware_poll()
 * (rtk_hardware_poll.c) instead of the NV seed kept in ITS
 * (CRYPTO_NV_SEED=0 / CRYPTO_EXT_RNG=1 in config_tfm_target.h).
 * The default config defines MBEDTLS_ENTROPY_NV_SEED unconditionally; cancel it
 * here so entropy.c does not reference tfm_plat_crypto_nv_seed_read/write.
 */
#define MBEDTLS_ENTROPY_HARDWARE_ALT
#undef  MBEDTLS_ENTROPY_NV_SEED

/*
 * No PSA persistent key storage: psa_crypto_storage.c calls psa_its_*, and ITS
 * is not built. All keys are volatile. Neither the NS image nor the S-side
 * services (BIOS/EC ML-DSA, SPDM, TAC) create persistent keys.
 */
#undef  MBEDTLS_PSA_CRYPTO_STORAGE_C
