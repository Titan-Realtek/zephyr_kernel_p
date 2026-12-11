/*
 * Realtek RTS5918: streaming Pure ML-DSA verify (FIPS 204, with context)
 * executed in the TF-M crypto partition on the LALU PQC + SHA3 engines.
 *
 * Usage (NS):
 *   rtk_psa_mldsa_verify_setup(5, pk, 2592, ctx, ctx_len);   // ML-DSA-87
 *   rtk_psa_mldsa_verify_set_sig(sig, 4627);
 *   for each message chunk: rtk_psa_mldsa_verify_update(chunk, len);
 *   status = rtk_psa_mldsa_verify_finish();   // PSA_SUCCESS = valid
 *
 * - mode: 2 / 3 / 5 = ML-DSA-44 / 65 / 87.
 * - The caller may reuse its buffers as soon as each call returns. With
 *   PSA_FRAMEWORK_HAS_MM_IOVEC (RTS5918 default) TF-M reads the iovecs in
 *   place, so an update chunk may be large (ECFW BIOS validation uses 32 KB);
 *   without it they are copied into CRYPTO_IOVEC_BUFFER_SIZE (5 KB) scratch
 *   and each chunk must stay <= ~4 KB.
 * - pk and sig are separate calls (kept for the non-MM-IOVEC case, where
 *   together, ~7 KB for ML-DSA-87, they do not fit the scratch).
 * - Only one verify can be open at a time; setup returns PSA_ERROR_BAD_STATE
 *   while another is open. Any error aborts the open verify; abort() is
 *   always safe.
 * - finish(): PSA_SUCCESS if the signature is valid,
 *   PSA_ERROR_INVALID_SIGNATURE otherwise.
 */
#ifndef PSA_RTK_MLDSA_H
#define PSA_RTK_MLDSA_H

#include <stddef.h>
#include <stdint.h>
#include "psa/crypto.h"

#ifdef __cplusplus
extern "C" {
#endif

psa_status_t rtk_psa_mldsa_verify_setup(uint32_t mode, const uint8_t *pk, size_t pk_len,
                                        const uint8_t *ctx, size_t ctx_len);
psa_status_t rtk_psa_mldsa_verify_set_sig(const uint8_t *sig, size_t sig_len);
psa_status_t rtk_psa_mldsa_verify_update(const uint8_t *msg, size_t msg_len);
psa_status_t rtk_psa_mldsa_verify_finish(void);
psa_status_t rtk_psa_mldsa_verify_abort(void);

#ifdef __cplusplus
}
#endif

#endif /* PSA_RTK_MLDSA_H */
