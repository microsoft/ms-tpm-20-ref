//** Introduction
//
// This header file is used to 'splice' the OpenSSL hash code into the TPM code.
//
#ifndef HASH_LIB_DEFINED
#define HASH_LIB_DEFINED

#define HASH_LIB_OSSL

#include <openssl/evp.h>
#include <openssl/sha.h>

#if ALG_SM3_256
#  if defined(OPENSSL_NO_SM3) || OPENSSL_VERSION_NUMBER < 0x10101010L
#    error "Current version of OpenSSL doesn't support SM3"
#  elif OPENSSL_VERSION_NUMBER >= 0x10200000L
#    include <openssl/sm3.h>
#  else
// OpenSSL 1.1.1 keeps smX.h headers in the include/crypto directory,
// and they do not get installed as part of the libssl package
#    define SM3_LBLOCK (64 / 4)

typedef struct SM3state_st
{
    unsigned int A, B, C, D, E, F, G, H;
    unsigned int Nl, Nh;
    unsigned int data[SM3_LBLOCK];
    unsigned int num;
} SM3_CTX;

int sm3_init(SM3_CTX* c);
int sm3_update(SM3_CTX* c, const void* data, size_t len);
int sm3_final(unsigned char* md, SM3_CTX* c);
#  endif  // OpenSSL < 1.2
#endif    // ALG_SM3_256

#include <openssl/ossl_typ.h>

//***************************************************************
//** Links to the OpenSSL HASH code
//***************************************************************

// Redefine the internal name used for each of the hash state structures to the
// name used by the library.
// These defines need to be known in all parts of the TPM so that the structure
// sizes can be properly computed when needed.
#define tpmHashStateSHA1_t    SHA_CTX
#define tpmHashStateSHA256_t  SHA256_CTX
#define tpmHashStateSHA384_t  SHA512_CTX
#define tpmHashStateSHA512_t  SHA512_CTX
#define tpmHashStateSM3_256_t SM3_CTX

// The defines below are only needed when compiling CryptHash.c or CryptSmac.c.
// This isolation is primarily to avoid name space collision. However, if there
// is a real collision, it will likely show up when the linker tries to put things
// together.

#ifdef _CRYPT_HASH_C_

_REDUCE_WARNING_LEVEL_(2)
#  include <string.h>
_NORMAL_WARNING_LEVEL_

typedef BYTE*       PBYTE;
typedef const BYTE* PCBYTE;

union ANY_HASH_STATE;

// Define the interface between CryptHash.c to the functions provided by the
// library. For each method, define the calling parameters of the method and then
// define how the method is invoked in CryptHash.c.
//
// All hashes are required to have the same calling sequence. If they don't, create
// a simple adaptation function that converts from the "standard" form of the call
// to the form used by the specific hash (and then send a nasty letter to the
// person who wrote the hash function for the library).
//
// The macro that calls the method also defines how the
// parameters get swizzled between the default form (in CryptHash.c)and the
// library form.
//
// Initialize the hash context
#  define HASH_START_METHOD_DEF void(HASH_START_METHOD)(PANY_HASH_STATE state)
#  define HASH_START(hashState) ((hashState)->def->method.start)(&(hashState)->state);

// Add data to the hash
#  define HASH_DATA_METHOD_DEF \
      void(HASH_DATA_METHOD)(PANY_HASH_STATE state, PCBYTE buffer, size_t size)
#  define HASH_DATA(hashState, dInSize, dIn) \
      ((hashState)->def->method.data)(&(hashState)->state, dIn, dInSize)

// Finalize the hash and get the digest
#  define HASH_END_METHOD_DEF \
      void(HASH_END_METHOD)(BYTE * buffer, PANY_HASH_STATE state)
#  define HASH_END(hashState, buffer) \
      ((hashState)->def->method.end)(buffer, &(hashState)->state)

// Copy the hash context
// Note: For import, export, and copy, memcpy() is used since there is no
// reformatting necessary between the internal and external forms.
#  define HASH_STATE_COPY_METHOD_DEF \
      void(HASH_STATE_COPY_METHOD)(  \
          PANY_HASH_STATE to, PCANY_HASH_STATE from, size_t size)
#  define HASH_STATE_COPY(hashStateOut, hashStateIn)            \
      ((hashStateIn)->def->method.copy)(&(hashStateOut)->state, \
                                        &(hashStateIn)->state,  \
                                        (hashStateIn)->def->contextSize)

// Copy (with reformatting when necessary) an internal hash structure to an
// external blob
#  define HASH_STATE_EXPORT_METHOD_DEF \
      void(HASH_STATE_EXPORT_METHOD)(BYTE * to, PCANY_HASH_STATE from, size_t size)
#  define HASH_STATE_EXPORT(to, hashStateFrom)           \
      ((hashStateFrom)->def->method.copyOut)(            \
          &(((BYTE*)(to))[offsetof(HASH_STATE, state)]), \
          &(hashStateFrom)->state,                       \
          (hashStateFrom)->def->contextSize)

// Copy from an external blob to an internal formate (with reformatting when
// necessary
#  define HASH_STATE_IMPORT_METHOD_DEF \
      void(HASH_STATE_IMPORT_METHOD)(  \
          PANY_HASH_STATE to, const BYTE* from, size_t size)
#  define HASH_STATE_IMPORT(hashStateTo, from)                   \
      ((hashStateTo)->def->method.copyIn)(                       \
          &(hashStateTo)->state,                                 \
          &(((const BYTE*)(from))[offsetof(HASH_STATE, state)]), \
          (hashStateTo)->def->contextSize)

// Wrapper functions. The code in CryptHash.c uses the internal designation for the
// functions. These wrap the library functions with signatures matching the
// HASH_*_METHOD typedefs.
static inline void OsslHashStateCopy(
    union ANY_HASH_STATE* to, const union ANY_HASH_STATE* from, size_t size)
{
    memcpy(to, from, size);
}
static inline void OsslHashStateExport(
    BYTE* to, const union ANY_HASH_STATE* from, size_t size)
{
    memcpy(to, from, size);
}
static inline void OsslHashStateImport(
    union ANY_HASH_STATE* to, const BYTE* from, size_t size)
{
    memcpy(to, from, size);
}

#  define DEFINE_OSSL_HASH_WRAPPERS(HASH, initFn, updateFn, finalFn)      \
      static inline void tpmHashStart_##HASH(union ANY_HASH_STATE* state) \
      {                                                                   \
          (void)initFn((tpmHashState##HASH##_t*)state);                   \
      }                                                                   \
      static inline void tpmHashData_##HASH(                              \
          union ANY_HASH_STATE* state, PCBYTE buffer, size_t size)        \
      {                                                                   \
          (void)updateFn((tpmHashState##HASH##_t*)state, buffer, size);   \
      }                                                                   \
      static inline void tpmHashEnd_##HASH(BYTE*                 buffer,  \
                                           union ANY_HASH_STATE* state)   \
      {                                                                   \
          (void)finalFn(buffer, (tpmHashState##HASH##_t*)state);          \
      }

#  if defined(__GNUC__)
#    pragma GCC diagnostic push
#    pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#  endif
#  if ALG_SHA1
DEFINE_OSSL_HASH_WRAPPERS(SHA1, SHA1_Init, SHA1_Update, SHA1_Final)
#    define tpmHashStateCopy_SHA1   OsslHashStateCopy
#    define tpmHashStateExport_SHA1 OsslHashStateExport
#    define tpmHashStateImport_SHA1 OsslHashStateImport
#  endif  // ALG_SHA1
#  if ALG_SHA256
DEFINE_OSSL_HASH_WRAPPERS(SHA256, SHA256_Init, SHA256_Update, SHA256_Final)
#    define tpmHashStateCopy_SHA256   OsslHashStateCopy
#    define tpmHashStateExport_SHA256 OsslHashStateExport
#    define tpmHashStateImport_SHA256 OsslHashStateImport
#  endif  // ALG_SHA256
#  if ALG_SHA384
DEFINE_OSSL_HASH_WRAPPERS(SHA384, SHA384_Init, SHA384_Update, SHA384_Final)
#    define tpmHashStateCopy_SHA384   OsslHashStateCopy
#    define tpmHashStateExport_SHA384 OsslHashStateExport
#    define tpmHashStateImport_SHA384 OsslHashStateImport
#  endif  // ALG_SHA384
#  if ALG_SHA512
DEFINE_OSSL_HASH_WRAPPERS(SHA512, SHA512_Init, SHA512_Update, SHA512_Final)
#    define tpmHashStateCopy_SHA512   OsslHashStateCopy
#    define tpmHashStateExport_SHA512 OsslHashStateExport
#    define tpmHashStateImport_SHA512 OsslHashStateImport
#  endif  // ALG_SHA512
#  if ALG_SM3_256
DEFINE_OSSL_HASH_WRAPPERS(SM3_256, sm3_init, sm3_update, sm3_final)
#    define tpmHashStateCopy_SM3_256   OsslHashStateCopy
#    define tpmHashStateExport_SM3_256 OsslHashStateExport
#    define tpmHashStateImport_SM3_256 OsslHashStateImport
#  endif  // ALG_SM3_256
#  if defined(__GNUC__)
#    pragma GCC diagnostic pop
#  endif

#  undef DEFINE_OSSL_HASH_WRAPPERS

#endif  // _CRYPT_HASH_C_

#define LibHashInit()
// This definition would change if there were something to report
#define HashLibSimulationEnd()

#endif  // HASH_LIB_DEFINED
