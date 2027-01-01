/*
 * simpleserial-mlkem.c  —  Trace & Glitch EP4
 *
 * SimpleSerial wrapper around ML-KEM-512 (FIPS 203) decapsulation, for
 * side-channel / TVLA capture on a ChipWhisperer target (CWLITEARM / STM32F3).
 *
 * A fixed keypair is generated once at boot; `sk` is the secret the capture
 * targets. The 768-byte ciphertext is larger than one SimpleSerial v2 frame,
 * so the host loads it in 128-byte chunks, then triggers one decapsulation.
 *
 * Protocol (SimpleSerial v2):
 *   'z'            reset the ciphertext write offset
 *   'c' <=128 B    append a chunk of the ciphertext at the current offset
 *   'd'            decapsulate ct under sk, trigger_high/low around the call
 *
 * Build: see the Makefile in this folder and EP4/README.md. Drop an
 * ML-KEM-512 implementation (PQClean clean, recommended) plus SHA-3
 * (fips202) into the firmware dir, then
 *   make PLATFORM=CWLITEARM SS_VER=SS_VER_2_1
 */

#include "hal.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "simpleserial.h"

/* ML-KEM-512 sizes (FIPS 203, fixed) */
#define MLKEM_CT_BYTES 768
#define MLKEM_SK_BYTES 1632
#define MLKEM_PK_BYTES 800
#define MLKEM_SS_BYTES 32
#define CT_CHUNK       128          /* 768 = 6 * 128; fits one SS v2 frame */

/*
 * Point these at your ML-KEM-512 implementation.
 *   PQClean (recommended): functions are namespaced — keep the mapping below.
 *   pqm4:                  exposes crypto_kem_keypair / crypto_kem_dec
 *                          unprefixed — comment the two #defines out.
 */
#define crypto_kem_keypair PQCLEAN_MLKEM512_CLEAN_crypto_kem_keypair
#define crypto_kem_dec     PQCLEAN_MLKEM512_CLEAN_crypto_kem_dec

extern int crypto_kem_keypair(uint8_t *pk, uint8_t *sk);
extern int crypto_kem_dec(uint8_t *ss, const uint8_t *ct, const uint8_t *sk);

static uint8_t pk[MLKEM_PK_BYTES];
static uint8_t sk[MLKEM_SK_BYTES];
static uint8_t ct[MLKEM_CT_BYTES];
static uint8_t ss[MLKEM_SS_BYTES];
static uint16_t ct_off = 0;

/*
 * Fixed, reproducible RNG so the on-device keypair is identical across resets.
 * Intentionally NOT secure — a leakage lab WANTS a stable secret key so the
 * TVLA "fixed" set really is fixed. Define MLKEM_HAVE_RANDOMBYTES if your
 * crypto tree already provides its RNG hook.
 *
 * NOTE: current PQClean namespaces this symbol as PQCLEAN_randombytes (that's
 * what kem.c calls). If you build against a tree that wants plain randombytes()
 * instead, rename this function accordingly.
 */
#ifndef MLKEM_HAVE_RANDOMBYTES
int PQCLEAN_randombytes(uint8_t *out, size_t outlen) {
    static uint32_t s = 0xC0FFEEu;
    for (size_t i = 0; i < outlen; i++) {
        s = s * 1103515245u + 12345u;   /* glibc LCG; deterministic on purpose */
        out[i] = (uint8_t)(s >> 16);
    }
    return 0;
}
#endif

/* 'z' : reset the ciphertext write offset before loading a new ciphertext. */
uint8_t ct_reset(uint8_t c, uint8_t sc, uint8_t l, uint8_t *in) {
    (void)c; (void)sc; (void)l; (void)in;
    ct_off = 0;
    return 0x00;
}

/* 'c' : append up to 128 bytes of the ciphertext at the current offset. */
uint8_t ct_chunk(uint8_t c, uint8_t sc, uint8_t l, uint8_t *in) {
    (void)c; (void)sc;
    if ((uint16_t)(ct_off + l) > MLKEM_CT_BYTES)
        return 0x11;                     /* would overflow the ct buffer */
    memcpy(ct + ct_off, in, l);
    ct_off = (uint16_t)(ct_off + l);
    return 0x00;
}

/* 'd' : decapsulate the loaded ciphertext under sk, with the trigger up. */
uint8_t decap(uint8_t c, uint8_t sc, uint8_t l, uint8_t *in) {
    (void)c; (void)sc; (void)l; (void)in;
    trigger_high();
    crypto_kem_dec(ss, ct, sk);
    trigger_low();
    ct_off = 0;
    return 0x00;                         /* ack carries success; ss not returned */
}

int main(void) {
    platform_init();
    init_uart();
    trigger_setup();

    /* One fixed keypair for the whole session. sk is the attack target. */
    crypto_kem_keypair(pk, sk);

    simpleserial_init();
    simpleserial_addcmd('z', 0,        ct_reset);
    simpleserial_addcmd('c', CT_CHUNK, ct_chunk);
    simpleserial_addcmd('d', 0,        decap);
    while (1)
        simpleserial_get();
}
