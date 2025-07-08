#include "rsa.h"
#include <string.h>
#include <stdlib.h> // For malloc, calloc, realloc, rand
#include <stdio.h>  // For NULL

//============================================
//bignum8 header
typedef struct _bignum8 {
    int length;
    int capacity;
    uint8_t* data;
} bignum8;

bignum8* bignum8_init(int capacity);
void bignum8_free(bignum8* b);
void bignum8_copy(bignum8* source, bignum8* dest);
int bignum8_multiply(bignum8* result, bignum8* a, bignum8* b);
int bignum8_bitlen(bignum8* v);
int bignum8_imodulate(bignum8* v, bignum8* n);
int bignum8_setlength(bignum8* b, int len);
uint8_t bignum8_getminlen(bignum8* v);
bignum8* bignum8_encode(bignum8* m, bignum8* n);
bignum8* bignum8_frombin(uint8_t* bin, int len);
//============================================

bignum8* bignum8_init(int capacity) {
    bignum8* b = malloc(sizeof(bignum8));
    if (b == NULL) {
        return NULL; // Allocation failed
    }
    b->length = 0;
    b->capacity = capacity;
    b->data = calloc(capacity, sizeof(uint8_t));
    if (b->data == NULL) {
        free(b); // Clean up partial allocation
        return NULL; // Allocation failed
    }
    return b;
}

void bignum8_free(bignum8* b) {
    if (b != NULL) {
        free(b->data);
        free(b);
    }
}

//copy value with adjusting capacity, returns 0 on success.
void bignum8_copy(bignum8* source, bignum8* dest) {
    int minlen = bignum8_getminlen(source);
    bignum8_setlength(dest, minlen);
    dest->length = minlen;
    memcpy(dest->data, source->data, minlen);
}

// FIX #3: Changed carry to uint32_t to prevent overflow
int bignum8_multiply(bignum8* result, bignum8* a, bignum8* b) {
    //result value: allocate and zero memory
    if (bignum8_setlength(result, a->length + b->length) != 0) {
        return -1; // Propagate memory error
    }
    for(int i = 0; i < a->length + b->length; i++) result->data[i] = 0;

    for(int i = 0; i < a->length; i++) {
        for(int j = 0; j < b->length; j++) {
            uint32_t carry = ((uint32_t)a->data[i] * b->data[j]);
            int k = 0;
            while(carry > 0) {
                if (i + j + k >= result->capacity) {
                    // This should not happen if setlength was successful, but as a safeguard:
                    return -1; // Bounds check failed
                }
                carry += result->data[i+j+k];
                result->data[i+j+k] = carry; // Truncates to lower 8 bits
                carry >>= 8;
                k++;
            }
        }
    }
    return 0;
}

//#####################################################

//shift right 1 bit
void shift_r1(unsigned char *a, int len) {
    // FIX #4: Removed confusing and likely incorrect check
    for(int i=0;i<len-1;i++) a[i]= (a[i]>>1) | ((a[i+1]&0x01)<<7);
    a[len-1]= (a[len-1]>>1);
}

//shift left 1 bit
void shift_l1(unsigned char *a, int len) {
    for(int i=len-1;i>0;i--) a[i]= (a[i]<<1) | ((a[i-1]&0x80)>>7);
    a[0]= (a[0]<<1);
}

//shift left 8 bits
void shift_l8(unsigned char *a, int len){
    for(int i=len-1;i>0;i--) a[i]=a[i-1];
    a[0]=0;
}

//get minimum length to hold number (left trim zeroes)
uint8_t bignum8_getminlen(bignum8* v){
    return (bignum8_bitlen(v)+7)/8;
}

//count number of bits
int bignum8_bitlen(bignum8* v){
    for(int i=v->length-1;i>=0;i--) {
        if(v->data[i]!=0) {
            int bit = 7;
            uint8_t mask = 1<<bit;
            while(mask) {
                if(v->data[i]&mask) return i*8+bit+1;
                mask >>= 1;
                bit--;
            }
        }
    }
    return 0;
}

int bignum8_imodulate(bignum8* v, bignum8* n){
    int vlen = bignum8_bitlen(v);
    int nlen = bignum8_bitlen(n);
    int shift = vlen-nlen; //v is this many bits shifted from n
    if(shift<0) return 0; //v<n -> all done

    //make sure one byte additional is available for shifting/subtracting/adding
    if (bignum8_setlength(n, (nlen+7)/8+1) != 0) return -1;
    if (bignum8_setlength(v, (vlen+7)/8+1) != 0) return -1;

    //shift n into bit position
    for(int i=0;i<shift%8;i++) {
        shift_l1(n->data,n->length);
    }

    while(shift>=0) {
        int byteshift = shift / 8;

        //subtract shifted n from v
        uint16_t carry = 0;
        for(int i=0;i<n->length;i++) {
            carry += v->data[byteshift+i];
            carry -= n->data[i];
            v->data[byteshift+i] = carry & 0xff;
            if(carry&0x100) carry=0xffff; else carry=0;
        }

        if(carry!=0) {
            //too much subtracted -> restore v by adding shifted n to v
            carry=0;
            for(int i=0;i<n->length;i++) {
                carry += v->data[byteshift+i];
                carry += n->data[i];
                v->data[byteshift+i] = carry & 0xff;
                if(carry&0x100) carry=1; else carry=0;
            }
        }

        shift--;
        if(shift>=0) {
            if((shift%8)==7) shift_l8(n->data,n->length);
            shift_r1(n->data,n->length);
        }
    }

    //set length
    v->length = bignum8_bitlen(v)/8+1;
    n->length = bignum8_bitlen(n)/8+1;
    return 0;
}

//adjust length
// FIX #1: Added checks for malloc/realloc failures
int bignum8_setlength(bignum8* b, int len) {
    if(b->capacity < len) {
        b->capacity = len;
        uint8_t* new_data = realloc(b->data, b->capacity);
        if (new_data == NULL) {
            return -1; // Reallocation failed
        }
        b->data = new_data;
    }
    for(int i=b->length; i<len; i++) b->data[i]=0; //zero the new bytes
    b->length = len;
    return 0;
}

//encode with exponent=3
bignum8* bignum8_encode(bignum8* m, bignum8* n) {
    bignum8 *v2 = bignum8_init(2*n->capacity);
    if (v2 == NULL) return NULL;
    bignum8 *v = bignum8_init(n->capacity);
    if (v == NULL) {
        bignum8_free(v2);
        return NULL;
    }

    bignum8_multiply(v2,m,m); //v2=m^2
    bignum8_imodulate(v2, n);
    bignum8_copy(v2,v); //v=m^2

    for(uint8_t i=0;i<RSA_E_ROUNDS-1;i++) {
        bignum8_multiply(v2,v,v); //v2=v^2
        bignum8_imodulate(v2, n);
        bignum8_copy(v2,v); //v=v^2
    }

    bignum8_multiply(v2, m, v); //v2=m^3
    bignum8_imodulate(v2, n);
    bignum8_free(v);
    return v2;
}

//reverse bin
bignum8* bignum8_frombin(uint8_t* bin, int len) {
    bignum8* v = bignum8_init(len+1); //alloc 1 byte extra to prevent reallocs when doing operations
    if (v == NULL) return NULL;
    v->length = len;
    for(int i = len-1; i>=0; i--) v->data[i] = bin[len-1-i];
    return v;
}

//returns 1 on success, 0 on failure
uint8_t bignum8_tobin(bignum8* v, uint8_t* bin, int len) {
    uint8_t minlen = bignum8_getminlen(v);
    if(minlen>len) return RSA_BUFFER_TO_SMALL_FOR_BIGNUM;
    memset(bin, 0, len);
    for(int i = minlen-1; i>=0; i--) bin[minlen-1-i] = v->data[i];
    return RSA_OK;
}


uint8_t rsa_encrypt_raw(uint8_t* modulus, uint8_t* msg_enc) {
    uint8_t retval;
    //check msg < modulus
    if(msg_enc[0] >= modulus[0]) return RSA_DATA_TOO_LARGE_FOR_MODULUS;

    //load modulus
    bignum8 *n8 = bignum8_frombin(modulus, RSA_BYTES);
    if (n8 == NULL) return RSA_MALLOC_FAILED;

    bignum8 *m8 = bignum8_frombin(msg_enc, RSA_BYTES);
    if (m8 == NULL) {
        bignum8_free(n8);
        return RSA_MALLOC_FAILED;
    }

    //compute crypt
    bignum8 *c8 = bignum8_encode(m8,n8);
    if (c8 == NULL) {
        bignum8_free(n8);
        bignum8_free(m8);
        return RSA_MALLOC_FAILED;
    }

    //store result
    retval = bignum8_tobin(c8, msg_enc, RSA_BYTES);

    bignum8_free(c8);
    bignum8_free(m8);
    bignum8_free(n8);

    return retval;
}

uint8_t rsa_encrypt_pkcs(uint8_t* modulus, uint8_t* msg, uint8_t msglen, uint8_t* rnd_enc) {
    if(msglen>RSA_BYTES-11) return RSA_DATA_TOO_LARGE_FOR_PADDING;

    //PKCS#1 v1.5 padding: 0x00 0x02 {random bytes != 0x00} 0x00 {msg[msglen]}
    //msg and rnd_enc are MSB first
    for(uint8_t i=0; i<msglen; i++) {
        rnd_enc[RSA_BYTES-1-i] = msg[msglen-1-i];
    }
    rnd_enc[RSA_BYTES-1-msglen]=0x00;

    // FIX #2: Use a simple pseudo-random generator for padding.
    // NOTE: This is NOT cryptographically secure. For a real product,
    // you would need a hardware-based random number generator.
    for(uint8_t i=RSA_BYTES-1-msglen-1; i>1; i--) {
        // Generate a pseudo-random byte that is not zero.
        uint8_t r = 0;
        while (r == 0) {
            r = rand() & 0xFF;
        }
        rnd_enc[i] = r;
    }

    rnd_enc[1] = 0x02;
    rnd_enc[0] = 0x00;

    return rsa_encrypt_raw(modulus, rnd_enc);
}
