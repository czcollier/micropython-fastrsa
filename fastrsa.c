// File: ~/pico-project/modules/fastrsa/fastrsa.c

#include "py/runtime.h"
#include "py/obj.h"
#include "py/mphal.h"
#include "rsa.h" // Include the microRSA header

// This is the Python-callable function: fastrsa.sign(message, n, d)
STATIC mp_obj_t fastrsa_sign(mp_obj_t message_obj, mp_obj_t n_obj, mp_obj_t d_obj) {
    // 1. Get the data from the Python arguments
    mp_buffer_info_t message_buf;
    mp_get_buffer_raise(message_obj, &message_buf, MP_BUFFER_READ);

    mp_buffer_info_t n_buf;
    mp_get_buffer_raise(n_obj, &n_buf, MP_BUFFER_READ);

    mp_buffer_info_t d_buf;
    mp_get_buffer_raise(d_obj, &d_buf, MP_BUFFER_READ);

    // 2. Set up the private key structure for microRSA
    rsa_pk_t private_key;
    private_key.bits = n_buf.len * 8; // Key size in bits
    memcpy(private_key.n, n_buf.buf, n_buf.len);
    memcpy(private_key.d, d_buf.buf, d_buf.len);

    // 3. Prepare a buffer for the signature.
    // The signature will have the same length as the key modulus (n).
    vstr_t vstr;
    vstr_init_len(&vstr, n_buf.len);
    byte *signature_buf = (byte*)vstr.buf;

    // 4. Call the C rsa_sign function
    int result = rsa_sign(&private_key, message_buf.buf, message_buf.len, signature_buf);

    if (result != 0) {
        mp_raise_msg(&mp_type_ValueError, "RSA signing failed");
    }

    // 5. Return the signature as a Python bytes object
    return mp_obj_new_str_from_vstr(&mp_type_bytes, &vstr);
}
// Define a Python function object that points to our C function
STATIC MP_DEFINE_CONST_FUN_OBJ_3(fastrsa_sign_obj, fastrsa_sign);

// Define the module's global dictionary
STATIC const mp_rom_map_elem_t fastrsa_module_globals_table[] = {
    { MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_fastrsa) },
    { MP_ROM_QSTR(MP_QSTR_sign), MP_ROM_PTR(&fastrsa_sign_obj) },
};
STATIC MP_DEFINE_CONST_DICT(fastrsa_module_globals, fastrsa_module_globals_table);

// Define the module object
const mp_obj_module_t fastrsa_user_cmodule = {
    .base = { &mp_type_module },
    .globals = (mp_obj_dict_t *)&fastrsa_module_globals,
};

// Register the module with MicroPython
MP_REGISTER_MODULE(MP_QSTR_fastrsa, fastrsa_user_cmodule);
