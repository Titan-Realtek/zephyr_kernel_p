#-------------------------------------------------------------------------------
# Copyright (c) 2020-2024, Arm Limited. All rights reserved.
# Copyright (c) 2022 Cypress Semiconductor Corporation (an Infineon company)
# or an affiliate of Cypress Semiconductor Corporation. All rights reserved.
#
# SPDX-License-Identifier: BSD-3-Clause
#
#-------------------------------------------------------------------------------

list(APPEND TFM_EXTRA_GENERATED_FILE_LIST_PATH ${CMAKE_CURRENT_LIST_DIR}/generated_file_list.yaml)

if(BL2)
    # OVERWRITE_ONLY: trailer only holds boot magic + image-OK flags, so a few
    # sectors suffice. Was 0x10000 (64K) which wasted ~56K of every code slot.
    set(BL2_TRAILER_SIZE 0x2000 CACHE STRING "Trailer size")
else()
    #No header if no bootloader, but keep IMAGE_CODE_SIZE the same
    set(BL2_TRAILER_SIZE 0x2400 CACHE STRING "Trailer size")
endif()

# Platform-specific configurations

set(CONFIG_TFM_USE_TRUSTZONE          ON)
set(TFM_MULTI_CORE_TOPOLOGY           OFF)

set(PLATFORM_HAS_ISOLATION_L3_SUPPORT ON)

# MM-IOVEC: secure services read NS iovecs in place instead of copying them into
# the crypto partition's 5120 B scratch. Needed for the 32 KB BIOS ML-DSA
# rtk_psa_mldsa_verify_update() chunks (and frees that scratch from S RAM).
# Valid for TFM_ISOLATION_LEVEL 1 only (check_config.cmake).
set(PSA_FRAMEWORK_HAS_MM_IOVEC        ON               CACHE BOOL      "Enable MM-IOVEC")

# Entropy from the PUFOTP TRNG (rtk_hardware_poll.c, CRYPTO_EXT_RNG=1 in
# config_tfm_target.h) instead of the NV seed in ITS. crypto_nv_seed.c calls
# psa_its_get/set, so it is dropped; together with the ITS-free crypto manifest
# below this lets PS / ITS / Platform / Attestation be disabled (CS27 parity).
set(PLATFORM_DEFAULT_NV_SEED          OFF              CACHE BOOL      "Use default NV seed implementation.")
set(TFM_MBEDCRYPTO_PLATFORM_EXTRA_CONFIG_PATH
    ${CMAKE_CURRENT_LIST_DIR}/mbedtls_extra_config.h
    CACHE PATH "Config to append to standard Mbed Crypto config, used by platforms to cnfigure feature support")
# Platform manifest list: crypto partition manifest without the ITS dependency.
set(TFM_MANIFEST_LIST
    ${CMAKE_CURRENT_LIST_DIR}/manifest/tfm_manifest_list.yaml
    CACHE PATH "Platform specific Secure Partition manifests file" FORCE)

set(MCUBOOT_USE_PSA_CRYPTO            ON               CACHE BOOL      "Enable the cryptographic abstraction layer to use PSA Crypto APIs")
set(MCUBOOT_SIGNATURE_TYPE            "EC-P256"        CACHE STRING    "Algorithm to use for signature validation [RSA-2048, RSA-3072, EC-P256, EC-P384]")
set(MCUBOOT_HW_KEY                    OFF              CACHE BOOL      "Whether to embed the entire public key in the image metadata instead of the hash only")
set(MCUBOOT_BUILTIN_KEY               ON               CACHE BOOL      "Use builtin key(s) for validation, no public key data is embedded into the image metadata")
