/*
 * Realtek RTS5918: streaming Pure ML-DSA verify (TFM_CRYPTO_GROUP_ID_RTK_MLDSA).
 *
 * NS calls the rtk_psa_mldsa_verify_* client API (psa/rtk_mldsa.h); this
 * partition runs the verify on the LALU SHA3 + PQC engines through
 * lalu_mldsa_verify_*() in the Realtek mbedcrypto fork (library/lalu/).
 * Data arrives in the iovecs. With PSA_FRAMEWORK_HAS_MM_IOVEC the SPM maps
 * the NS buffers in place (psa_map_invec, range already checked against the
 * caller's NS memory by tfm_hal_memory_check); otherwise they are copied
 * into the crypto scratch. Either way only in_vec[].base/len are used.
 */

#include <stddef.h>
#include <stdint.h>

#include "tfm_crypto_api.h"
#include "tfm_crypto_defs.h"

#include "lalu_dilithium.h"

/* The one streaming verify the system can have open: until finish/abort it
 * owns the SHA3 engine state and the PQC ERAM (pk/sig). */
static lalu_mldsa_verify_ctx g_mldsa_vctx;

psa_status_t tfm_crypto_rtk_mldsa_interface(psa_invec in_vec[],
                                            psa_outvec out_vec[])
{
    const struct tfm_crypto_pack_iovec *iov = in_vec[0].base;
    int rc;

    (void)out_vec;

    switch (iov->function_id) {
    case TFM_CRYPTO_RTK_MLDSA_VERIFY_SETUP_SID: {
        int mode = (int)iov->alg;

        if (in_vec[1].base == NULL || in_vec[1].len != lalu_mldsa_pk_size(mode) ||
            in_vec[2].len > 255) {
            return PSA_ERROR_INVALID_ARGUMENT;
        }
        rc = lalu_mldsa_verify_start(&g_mldsa_vctx, mode, in_vec[1].base,
                                     in_vec[2].base, (uint8_t)in_vec[2].len);
        /* fails only if another verify is still open (args checked above) */
        return (rc == 0) ? PSA_SUCCESS : PSA_ERROR_BAD_STATE;
    }
    case TFM_CRYPTO_RTK_MLDSA_VERIFY_SET_SIG_SID:
        rc = lalu_mldsa_verify_set_sig(&g_mldsa_vctx, in_vec[1].base, in_vec[1].len);
        return (rc == 0) ? PSA_SUCCESS : PSA_ERROR_INVALID_ARGUMENT;
    case TFM_CRYPTO_RTK_MLDSA_VERIFY_UPDATE_SID:
        rc = lalu_mldsa_verify_update(&g_mldsa_vctx, in_vec[1].base, in_vec[1].len);
        return (rc == 0) ? PSA_SUCCESS : PSA_ERROR_BAD_STATE;
    case TFM_CRYPTO_RTK_MLDSA_VERIFY_FINISH_SID:
        rc = lalu_mldsa_verify_finish(&g_mldsa_vctx);
        return (rc == 0) ? PSA_SUCCESS : PSA_ERROR_INVALID_SIGNATURE;
    case TFM_CRYPTO_RTK_MLDSA_VERIFY_ABORT_SID:
        lalu_mldsa_verify_abort(&g_mldsa_vctx);
        return PSA_SUCCESS;
    default:
        return PSA_ERROR_NOT_SUPPORTED;
    }
}
