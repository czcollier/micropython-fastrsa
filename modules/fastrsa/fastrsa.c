// File: ~/pico-project/modules/fastrsa/fastrsa.c

#include "py/runtime.h"
#include "py/obj.h"

// Include the necessary mbedtls headers
#include "mbedtls/rsa.h"
#include "mbedtls/pk.h"
#include "mbedtls/entropy.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/md.h"

#ifndef STATIC
#define STATIC static
#endif

// The Python-callable function.
STATIC mp_obj_t fastrsa_sign(size_t n_args, const mp_obj_t *args) {
    // We expect 6 arguments: message, n, e, d, p, q
    mp_obj_t message_obj = args[0];
    mp_obj_t n_obj = args[1];
    mp_obj_t e_obj = args[2];
    mp_obj_t d_obj = args[3];
    mp_obj_t p_obj = args[4];
    mp_obj_t q_obj = args[5];

    mp_buffer_info_t message_buf;
    mp_get_buffer_raise(message_obj, &message_buf, MP_BUFFER_READ);

    mbedtls_rsa_context rsa;
    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context ctr_drbg;
    const char *pers = "rsa_sign";
    int ret = 1;

    mbedtls_rsa_init(&rsa);
    mbedtls_ctr_drbg_init(&ctr_drbg);
    mbedtls_entropy_init(&entropy);

    ret = mbedtls_ctr_drbg_seed(&ctr_drbg, mbedtls_entropy_func, &entropy,
                               (const unsigned char *)pers, strlen(pers));
    if (ret != 0) {
        mp_raise_msg(&mp_type_ValueError, MP_ERROR_TEXT("mbedtls: Failed to seed RNG"));
    }

    mp_buffer_info_t n_buf, e_buf, d_buf, p_buf, q_buf;
    mp_get_buffer_raise(n_obj, &n_buf, MP_BUFFER_READ);
    mp_get_buffer_raise(e_obj, &e_buf, MP_BUFFER_READ);
    mp_get_buffer_raise(d_obj, &d_buf, MP_BUFFER_READ);
    mp_get_buffer_raise(p_obj, &p_buf, MP_BUFFER_READ);
    mp_get_buffer_raise(q_obj, &q_buf, MP_BUFFER_READ);

    mbedtls_rsa_import_raw(&rsa,
                           n_buf.buf, n_buf.len,
                           p_buf.buf, p_buf.len,
                           q_buf.buf, q_buf.len,
                           d_buf.buf, d_buf.len,
                           e_buf.buf, e_buf.len);

    ret = mbedtls_rsa_complete(&rsa);
    if (ret != 0) {
        mbedtls_rsa_free(&rsa);
        mp_raise_msg(&mp_type_ValueError, MP_ERROR_TEXT("mbedtls: Failed to complete key"));
    }

    unsigned char hash[32];
    mbedtls_md(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), message_buf.buf, message_buf.len, hash);

    unsigned char signature_buf[MBEDTLS_MPI_MAX_SIZE];
    size_t key_len = mbedtls_rsa_get_len(&rsa);

    ret = mbedtls_rsa_rsassa_pkcs1_v15_sign(&rsa, 
                                            mbedtls_ctr_drbg_random, 
                                            &ctr_drbg,
                                            MBEDTLS_MD_SHA256,
                                            32,
                                            hash,
                                            signature_buf);
    if (ret != 0) {
        mbedtls_rsa_free(&rsa);
        mp_raise_msg(&mp_type_ValueError, MP_ERROR_TEXT("mbedtls: Signing failed"));
    }

    mbedtls_rsa_free(&rsa);
    mbedtls_ctr_drbg_free(&ctr_drbg);
    mbedtls_entropy_free(&entropy);

    return mp_obj_new_bytes(signature_buf, key_len);
}
STATIC MP_DEFINE_CONST_FUN_OBJ_VAR_BETWEEN(fastrsa_sign_obj, 6, 6, fastrsa_sign);

STATIC const mp_rom_map_elem_t fastrsa_module_globals_table[] = {
    { MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_fastrsa) },
    { MP_ROM_QSTR(MP_QSTR_sign), MP_ROM_PTR(&fastrsa_sign_obj) },
};
STATIC MP_DEFINE_CONST_DICT(fastrsa_module_globals, fastrsa_module_globals_table);

const mp_obj_module_t fastrsa_user_cmodule = {
    .base = { &mp_type_module },
    .globals = (mp_obj_dict_t *)&fastrsa_module_globals,
};

MP_REGISTER_MODULE(MP_QSTR_fastrsa, fastrsa_user_cmodule);