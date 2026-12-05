//** Introduction
//
// This header file is used to 'splice' the OpenSSL library into the TPM code.
//
// The support required of a library are a hash module, a block cipher module and
// portions of a big number library.

// All of the library-dependent headers should have the same guard to that only the
// first one gets defined.
#ifndef SYM_LIB_DEFINED
#define SYM_LIB_DEFINED

#define SYM_LIB_OSSL

#include <openssl/aes.h>

#if ALG_SM4
#  if defined(OPENSSL_NO_SM4) || OPENSSL_VERSION_NUMBER < 0x10101010L
#    error "Current version of OpenSSL doesn't support SM4"
#  elif OPENSSL_VERSION_NUMBER >= 0x10200000L
#    include <openssl/sm4.h>
#  else
// OpenSSL 1.1.1 keeps smX.h headers in the include/crypto directory,
// and they do not get installed as part of the libssl package

#    define SM4_KEY_SCHEDULE 32

typedef struct SM4_KEY_st
{
    uint32_t rk[SM4_KEY_SCHEDULE];
} SM4_KEY;

int  SM4_set_key(const uint8_t* key, SM4_KEY* ks);
void SM4_encrypt(const uint8_t* in, uint8_t* out, const SM4_KEY* ks);
void SM4_decrypt(const uint8_t* in, uint8_t* out, const SM4_KEY* ks);
#  endif  // OpenSSL < 1.2
#endif    // ALG_SM4

#if ALG_CAMELLIA
#  include <openssl/camellia.h>
#endif

#include <openssl/bn.h>
#include <openssl/ossl_typ.h>

//***************************************************************
//** Links to the OpenSSL symmetric algorithms.
//***************************************************************

// The Crypt functions that call the block encryption function use the parameters
// in the order:
//  1) keySchedule
//  2) in buffer
//  3) out buffer
// Since open SSL uses the order in encryptoCall_t above, need to swizzle the
// values to the order required by the library.
#define SWIZZLE(keySchedule, in, out) \
    (const BYTE*)(in), (BYTE*)(out), (void*)(keySchedule)

// Define the order of parameters to the library functions that do block encryption
// and decryption.
typedef void (*TpmCryptSetSymKeyCall_t)(const BYTE* in, BYTE* out, void* keySchedule);

//***************************************************************
//** Links to the OpenSSL AES code
//***************************************************************
// Macros to set up the encryption/decryption key schedules
//
// AES:
#define TpmCryptSetEncryptKeyAES(key, keySizeInBits, schedule) \
    AES_set_encrypt_key((key), (keySizeInBits), (tpmKeyScheduleAES*)(schedule))
#define TpmCryptSetDecryptKeyAES(key, keySizeInBits, schedule) \
    AES_set_decrypt_key((key), (keySizeInBits), (tpmKeyScheduleAES*)(schedule))

// Wrapper functions for encryption calls to specific algorithms. This should be used
// sparingly. Currently, only used by CryptSym.c and CryptRand.c
//
// When using these calls, to call the AES block encryption code, the caller
// should use:
//      TpmCryptEncryptAES(SWIZZLE(keySchedule, in, out));
#if defined(__GNUC__)
#  pragma GCC diagnostic push
#  pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
static inline void TpmCryptEncryptAES(const BYTE* in, BYTE* out, void* keySchedule)
{
    AES_encrypt(in, out, (const AES_KEY*)keySchedule);
}
static inline void TpmCryptDecryptAES(const BYTE* in, BYTE* out, void* keySchedule)
{
    AES_decrypt(in, out, (const AES_KEY*)keySchedule);
}
#if defined(__GNUC__)
#  pragma GCC diagnostic pop
#endif
#define tpmKeyScheduleAES  AES_KEY

//***************************************************************
//** Links to the OpenSSL SM4 code
//***************************************************************
// Macros to set up the encryption/decryption key schedules
#define TpmCryptSetEncryptKeySM4(key, keySizeInBits, schedule) \
    SM4_set_key((key), (tpmKeyScheduleSM4*)(schedule))
#define TpmCryptSetDecryptKeySM4(key, keySizeInBits, schedule) \
    SM4_set_key((key), (tpmKeyScheduleSM4*)(schedule))

// Wrapper functions for encryption calls to specific algorithms. This should be used
// sparingly.
#if ALG_SM4
static inline void TpmCryptEncryptSM4(const BYTE* in, BYTE* out, void* keySchedule)
{
    SM4_encrypt(in, out, (const SM4_KEY*)keySchedule);
}
static inline void TpmCryptDecryptSM4(const BYTE* in, BYTE* out, void* keySchedule)
{
    SM4_decrypt(in, out, (const SM4_KEY*)keySchedule);
}
#endif  // ALG_SM4
#define tpmKeyScheduleSM4  SM4_KEY

//***************************************************************
//** Links to the OpenSSL CAMELLIA code
//***************************************************************
// Macros to set up the encryption/decryption key schedules
#define TpmCryptSetEncryptKeyCAMELLIA(key, keySizeInBits, schedule) \
    Camellia_set_key((key), (keySizeInBits), (tpmKeyScheduleCAMELLIA*)(schedule))
#define TpmCryptSetDecryptKeyCAMELLIA(key, keySizeInBits, schedule) \
    Camellia_set_key((key), (keySizeInBits), (tpmKeyScheduleCAMELLIA*)(schedule))

// Wrapper functions for encryption calls to specific algorithms. This should be used
// sparingly.
#if ALG_CAMELLIA
#  if defined(__GNUC__)
#    pragma GCC diagnostic push
#    pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#  endif
static inline void TpmCryptEncryptCAMELLIA(
    const BYTE* in, BYTE* out, void* keySchedule)
{
    Camellia_encrypt(in, out, (const CAMELLIA_KEY*)keySchedule);
}
static inline void TpmCryptDecryptCAMELLIA(
    const BYTE* in, BYTE* out, void* keySchedule)
{
    Camellia_decrypt(in, out, (const CAMELLIA_KEY*)keySchedule);
}
#  if defined(__GNUC__)
#    pragma GCC diagnostic pop
#  endif
#endif  // ALG_CAMELLIA
#define tpmKeyScheduleCAMELLIA  CAMELLIA_KEY

// Forward reference

typedef union tpmCryptKeySchedule_t tpmCryptKeySchedule_t;

// This definition would change if there were something to report
#define SymLibSimulationEnd()

#endif  // SYM_LIB_DEFINED
