/*
 * Copyright (c) 2026, Realtek. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * RTS5918 PUFOTP TRNG entropy source for Mbed TLS (MBEDTLS_ENTROPY_HARDWARE_ALT).
 *
 * The TRNG sits in the PUFOTP block at 0x40300000 + 0x1200. The flow follows
 * TRNG_GenerateRandom() in rts5979_secure_bootloader Nsc_api/rng_api.c (same
 * PUFOTP IP), with one change: when the health test never reaches RUN, this
 * returns an error instead of handing out FIFO data.
 *
 *   enable (fun_en|clk_en) -> poll status: RUN = ready, HALT = entropy error
 *   on HALT/timeout: enable report, read report, disable, clear health test +
 *   FIFO, wait for "FIFO cleared", retry (max RTK_TRNG_MAX_RETRY)
 *   read rn_dat one 32-bit word at a time.
 *
 * The TRNG is left running after a successful read; PUFOTP clock/reset is also
 * driven by the NS OTP code (Jupiter/smc_rtk/HwOtp.c HwPuf_active()), so the
 * enable step is redone on every call.
 */

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "mbedtls/entropy.h"

#define RTK_SYSTEM_IPCLK0       (0x40100008ul)
#define RTK_IPCLK0_OTP          (0x1ul << 29)       /* PUF_OTP IP clock power */

#define RTK_TRNG_BASE           (0x40300000ul + 0x1200ul)
#define RTK_TRNG_STS            (*(volatile uint32_t *)(RTK_TRNG_BASE + 0x10ul))
#define RTK_TRNG_OP             (*(volatile uint32_t *)(RTK_TRNG_BASE + 0x20ul))
#define RTK_TRNG_RPT(i)         (*(volatile uint32_t *)(RTK_TRNG_BASE + 0x40ul + ((i) * 4ul)))
#define RTK_TRNG_HTCLR          (*(volatile uint32_t *)(RTK_TRNG_BASE + 0x6Cul))
#define RTK_TRNG_DAT            (*(volatile uint32_t *)(RTK_TRNG_BASE + 0x70ul))

#define RTK_TRNG_OP_ENABLE      (0x3ul)     /* fun_en = 1, clk_en = 1 */
#define RTK_TRNG_OP_ENABLE_RPT  (0xBul)     /* + rpt_en */
#define RTK_TRNG_OP_DISABLE     (0x2ul)     /* fun_en = 0, clk_en = 1 */
#define RTK_TRNG_HTCLR_ALL      (0x1ul)

#define RTK_TRNG_STS_FIFO_CLR   (0x1ul << 1)    /* all FIFO cleared */
#define RTK_TRNG_STS_RUN        (0x1ul << 10)   /* generating data */
#define RTK_TRNG_STS_HALT       (0x1ul << 11)   /* entropy (health test) error */

#define RTK_TRNG_READY_TIMEOUT  (100000u)
#define RTK_TRNG_MAX_RETRY      (5u)
#define RTK_TRNG_RPT_NUM        (10u)

static int rtk_trng_start(void)
{
    uint32_t retry;
    uint32_t timeout;
    uint32_t sts;
    uint32_t i;

    *(volatile uint32_t *)RTK_SYSTEM_IPCLK0 |= RTK_IPCLK0_OTP;

    for (retry = 0; retry < RTK_TRNG_MAX_RETRY; retry++) {
        RTK_TRNG_OP = RTK_TRNG_OP_ENABLE;

        for (timeout = RTK_TRNG_READY_TIMEOUT; timeout > 0u; timeout--) {
            sts = RTK_TRNG_STS;
            if ((sts & RTK_TRNG_STS_HALT) != 0u) {
                break;
            }
            if ((sts & RTK_TRNG_STS_RUN) != 0u) {
                return 0;
            }
        }

        /* HALT or timeout: dump the health report, then clear and retry. */
        RTK_TRNG_OP = RTK_TRNG_OP_ENABLE_RPT;
        for (i = 0; i < RTK_TRNG_RPT_NUM; i++) {
            (void)RTK_TRNG_RPT(i);
        }
        RTK_TRNG_OP = RTK_TRNG_OP_DISABLE;
        RTK_TRNG_HTCLR = RTK_TRNG_HTCLR_ALL;
        for (timeout = RTK_TRNG_READY_TIMEOUT; timeout > 0u; timeout--) {
            if ((RTK_TRNG_STS & RTK_TRNG_STS_FIFO_CLR) != 0u) {
                break;
            }
        }
    }

    return -1;
}

int mbedtls_hardware_poll(void *data, unsigned char *output, size_t len, size_t *olen)
{
    size_t offset = 0;
    size_t chunk;
    uint32_t word;

    (void)data;

    if (olen == NULL) {
        return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
    }
    *olen = 0;

    if ((output == NULL) && (len != 0u)) {
        return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
    }

    if (rtk_trng_start() != 0) {
        return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
    }

    while (offset < len) {
        word = RTK_TRNG_DAT;
        chunk = ((len - offset) < sizeof(word)) ? (len - offset) : sizeof(word);
        memcpy(output + offset, &word, chunk);
        offset += chunk;
    }
    word = 0;

    *olen = len;
    return 0;
}
