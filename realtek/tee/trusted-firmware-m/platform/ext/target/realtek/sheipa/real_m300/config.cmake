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

set(MCUBOOT_USE_PSA_CRYPTO            ON               CACHE BOOL      "Enable the cryptographic abstraction layer to use PSA Crypto APIs")
set(MCUBOOT_SIGNATURE_TYPE            "EC-P256"        CACHE STRING    "Algorithm to use for signature validation [RSA-2048, RSA-3072, EC-P256, EC-P384]")
set(MCUBOOT_HW_KEY                    OFF              CACHE BOOL      "Whether to embed the entire public key in the image metadata instead of the hash only")
set(MCUBOOT_BUILTIN_KEY               ON               CACHE BOOL      "Use builtin key(s) for validation, no public key data is embedded into the image metadata")
