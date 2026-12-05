
//** Introduction
//
// This header file is used to 'splice' the wolfcrypt hash code into the TPM code.
//
#ifndef HASH_LIB_DEFINED
#define HASH_LIB_DEFINED

#define HASH_LIB_WOLF

#ifndef WOLFSSL_USER_SETTINGS
#  define WOLFSSL_USER_SETTINGS
#endif

#if ALG_SHA384 || ALG_SHA512
#  define WOLFSSL_SHA512
#endif

#if ALG_SM3_256
#  error "Wolf doesn't support ALG_SM3_256"
#endif

#include <wolfssl/wolfcrypt/sha.h>
#include <wolfssl/wolfcrypt/sha256.h>
#include <wolfssl/wolfcrypt/sha512.h>

//***************************************************************
//** Links to the wolfcrypt HASH code
//***************************************************************

// Redefine the internal name used for each of the hash state structures to the
// name used by the library.
// These defines need to be known in all parts of the TPM so that the structure
// sizes can be properly computed when needed.

#define tpmHashStateSHA1_t   wc_Sha
#define tpmHashStateSHA256_t wc_Sha256
#define tpmHashStateSHA384_t wc_Sha512
#define tpmHashStateSHA512_t wc_Sha512

#if ALG_SM3
#  error "The version of WolfCrypt used by this code does not support SM3"
#endif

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
      void(HASH_END_METHOD)(PANY_HASH_STATE state, BYTE * buffer)
#  define HASH_END(hashState, buffer) \
      ((hashState)->def->method.end)(&(hashState)->state, buffer)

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
static inline void WolfHashStateCopy(
    union ANY_HASH_STATE* to, const union ANY_HASH_STATE* from, size_t size)
{
    memcpy(to, from, size);
}
static inline void WolfHashStateExport(
    BYTE* to, const union ANY_HASH_STATE* from, size_t size)
{
    memcpy(to, from, size);
}
static inline void WolfHashStateImport(
    union ANY_HASH_STATE* to, const BYTE* from, size_t size)
{
    memcpy(to, from, size);
}

#  define DEFINE_WOLF_HASH_WRAPPERS(HASH, initFn, updateFn, finalFn)            \
      static inline void tpmHashStart_##HASH(union ANY_HASH_STATE* state)       \
      {                                                                         \
          (void)initFn((tpmHashState##HASH##_t*)state);                         \
      }                                                                         \
      static inline void tpmHashData_##HASH(                                    \
          union ANY_HASH_STATE* state, PCBYTE buffer, size_t size)              \
      {                                                                         \
          (void)updateFn((tpmHashState##HASH##_t*)state, buffer, (word32)size); \
      }                                                                         \
      static inline void tpmHashEnd_##HASH(union ANY_HASH_STATE* state,         \
                                           BYTE*                 buffer)        \
      {                                                                         \
          (void)finalFn((tpmHashState##HASH##_t*)state, buffer);                \
      }

#  if ALG_SHA1
DEFINE_WOLF_HASH_WRAPPERS(SHA1, wc_InitSha, wc_ShaUpdate, wc_ShaFinal)
#    define tpmHashStateCopy_SHA1   WolfHashStateCopy
#    define tpmHashStateExport_SHA1 WolfHashStateExport
#    define tpmHashStateImport_SHA1 WolfHashStateImport
#  endif  // ALG_SHA1
#  if ALG_SHA256
DEFINE_WOLF_HASH_WRAPPERS(SHA256, wc_InitSha256, wc_Sha256Update, wc_Sha256Final)
#    define tpmHashStateCopy_SHA256   WolfHashStateCopy
#    define tpmHashStateExport_SHA256 WolfHashStateExport
#    define tpmHashStateImport_SHA256 WolfHashStateImport
#  endif  // ALG_SHA256
#  if ALG_SHA384
DEFINE_WOLF_HASH_WRAPPERS(SHA384, wc_InitSha384, wc_Sha384Update, wc_Sha384Final)
#    define tpmHashStateCopy_SHA384   WolfHashStateCopy
#    define tpmHashStateExport_SHA384 WolfHashStateExport
#    define tpmHashStateImport_SHA384 WolfHashStateImport
#  endif  // ALG_SHA384
#  if ALG_SHA512
DEFINE_WOLF_HASH_WRAPPERS(SHA512, wc_InitSha512, wc_Sha512Update, wc_Sha512Final)
#    define tpmHashStateCopy_SHA512   WolfHashStateCopy
#    define tpmHashStateExport_SHA512 WolfHashStateExport
#    define tpmHashStateImport_SHA512 WolfHashStateImport
#  endif  // ALG_SHA512

#  undef DEFINE_WOLF_HASH_WRAPPERS

#endif  // _CRYPT_HASH_C_

#define LibHashInit()
// This definition would change if there were something to report
#define HashLibSimulationEnd()

#endif  // HASH_LIB_DEFINED
