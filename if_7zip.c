/*
  Copyright (c) 1990-2026 Info-ZIP.  All rights reserved.

  See the accompanying file LICENSE, version 2009-Jan-02 or later
  (the contents of which are also included in unzip.h) for terms of use.
  If, for some reason, all these files are missing, the Info-ZIP license
  also may be found at:  ftp://ftp.info-zip.org/pub/infozip/license.html
*/
/*---------------------------------------------------------------------------
 *
 * if_7zip.c
 *
 * Consolidated 7-Zip interface functions. MAL 2026-12-01
 *
 *---------------------------------------------------------------------------
 *
 * LZMA interface functions.
 *
 *   SzAlloc_lzma()
 *   SzFree_lzma()
 *
 *   alloc_lzma()
 *   g_lzma_clzma_props_dicsize_vf()
 *   g_lzma_clzma_props_lc_vf()
 *   g_lzma_clzma_props_lp_vf()
 *   g_lzma_clzma_props_pb_vf()
 *   g_lzma_construct_allocate()
 *   g_lzma_dec_init()
 *   g_lzma_free()
 *   g_lzma_prep_alloc_free()
 *   g_lzma_props_decode()
 *   g_lzma_state_lzma_pf()
 *   version_lzma()
 *
 *---------------------------------------------------------------------------
 *
 * PPMd+ interface functions.
 *
 *   SzAlloc_ppmd()
 *   SzFree_ppmd()
 *
 *   alloc_ppmd()
 *   g_ppmd_szios_extra_pf()
 *   g_ppmd_szios_res_pf()
 *   g_ppmd8_alloc()
 *   g_ppmd8_decode_symbol()
 *   g_ppmd8_free()
 *   g_ppmd8_pf()
 *   g_ppmd8_prep()
 *   g_ppmd8_range_dec_finished_ok()
 *   g_ppmd8_range_dec_init()
 *   g_ppmd8_stream()
 *   nextbyte_eof_ppmd()
 *   ppmd8_consts()
 *   sz_error_data_ppmd_f()
 *   version_ppmd()
 *
 *---------------------------------------------------------------------------
 *
 * XZ interface functions.
 *
 *   SzAlloc_xz()
 *  SzFree_xz()
 *
 *  alloc_xz()
 *  g_xz_block_code()
 *  g_xz_block_finish()
 *  g_xz_block_init()
 *  g_xz_check_size()
 *  g_xz_check_supported()
 *  g_xz_check_type()
 *  g_xz_crc32()
 *  g_xz_crc32_update()
 *  g_xz_free()
 *  g_xz_index_add_block()
 *  g_xz_index_add_record()
 *  g_xz_index_verify()
 *  g_xz_lzma2_dict_size()
 *  g_xz_num_total_blocks()
 *  g_xz_prep_alloc_free()
 *  g_xz_stream_init()
 *  version_xz()
 *  xz_consts()
 *
 */


#define UNZIP_INTERNAL
#include "unzip.h"              /* Get IZ_7ZIP right first. */

#ifdef IZ_7ZIP

# include <string.h>
# include "szip/CpuArch.h"
# include "szip/SzCrc.h"
# include "szip/SzTypes.h"
# include "szip/SzVersion.h"
# include "szip/LzmaDec.h"
# include "szip/Lzma2Dec.h"
# include "szip/Ppmd8.h"
# include "szip/Sha256.h"
# include "szip/Xz.h"
# include "szip/XzCrc64.h"

/****************************************************************************
 *
 * LZMA interface
 *
 ****************************************************************************/

/* Structure declarations. */

/* Global structure pointer macro.
 */
# define G_LZMA_P ((struct_lzma_t *)(G.struct_lzma_p))


/* Global LZMA structure.
 */
typedef struct
{
  ISzAlloc g_Alloc_lzma;        /* Memory allocation function structure. */
  CLzmaProps clzma_props;       /* LZMA properties. */
  CLzmaDec state_lzma;          /* LZMA context. */
} struct_lzma_t;


/* 2011-12-24  SMS.
 * 7-ZIP offers memory allocation functions with diagnostics conditional
 * on _SZ_ALLOC_DEBUG: lzma/Alloc.c: MyAlloc(), MyFree().  Using these
 * functions complicates linking with separately conditional LZMA and
 * PPMd support, so it's easier to use plain malloc() and free() here,
 * or else add the diagnostic messages to these Sz* functions, rather
 * than drag lzma/Alloc.c into the picture.  To use the lzma/Alloc.c
 * functions, add
 *    #include "lzma/Alloc.h"
 * above, change malloc() and free() below to MyAlloc() and MyFree(),
 * and add lzma/Alloc.* back to the builders.  (And then solve the other
 * problems.)
 */


/* Functions. */

/* 7-Zip memory alloc+free functions.
 */
static zvoid *SzAlloc_lzma( const struct ISzAlloc *p, size_t size) \
 { p = p; return izu_malloc(size); }

static zvoid SzFree_lzma( const struct ISzAlloc *p, zvoid *address) \
 { p = p; izu_free(address); }


/* Allocate a global LZMA structure.
 */
zvoid *alloc_lzma()
{
  return izu_malloc( sizeof( struct_lzma_t));
}


/* Return value of global structure member clzma_props.dicSize.
 */
UInt32 g_lzma_clzma_props_dicsize_vf( __GPRO)
{
  return (G_LZMA_P->clzma_props.dicSize);
}


/* Return value of global structure member clzma_props.lc.
 */
Byte g_lzma_clzma_props_lc_vf( __GPRO)
{
  return (G_LZMA_P->clzma_props.lc);
}


/* Return value of global structure member clzma_props.lp.
 */
Byte g_lzma_clzma_props_lp_vf( __GPRO)
{
  return (G_LZMA_P->clzma_props.lp);
}


/* Return value of global structure member clzma_props.pb.
 */
Byte g_lzma_clzma_props_pb_vf( __GPRO)
{
  return (G_LZMA_P->clzma_props.pb);
}


/* Construct and allocate the storage for 7-Zip LZMA.  (Do once.)
 */
int g_lzma_construct_allocate( __GPRO__ unsigned char *lzma_props)
{
  LzmaDec_Construct( &G_LZMA_P->state_lzma);

  return LzmaDec_Allocate( &G_LZMA_P->state_lzma, lzma_props,
     LZMA_PROPS_SIZE, &G_LZMA_P->g_Alloc_lzma);
}


/* LZMA decode initialize.
 */
zvoid g_lzma_dec_init( __GPRO)
{
  LzmaDec_Init( &G_LZMA_P->state_lzma);
}


/* Free any LZMA storage.  (Assume that G_LZMA_P is non-NULL.)
 */
zvoid g_lzma_free( __GPRO)
{
  /* Free any LZMA-related dynamic storage.
   * (Note that LzmaDec_Free() does not check for pointer validity.
   * For complete safety, ->state_lzma.probs and -> state_lzma.dic could
   * be checked.
   */
  LzmaDec_Free( &G_LZMA_P->state_lzma, &G_LZMA_P->g_Alloc_lzma);
}


/* Set alloc+free functions for 7-Zip LZMA.  (Do once.)
 */
zvoid g_lzma_prep_alloc_free( __GPRO)
{
  /* Set the 7-Zip alloc+free functions. */
  G_LZMA_P->g_Alloc_lzma.Alloc = SzAlloc_lzma;
  G_LZMA_P->g_Alloc_lzma.Free = SzFree_lzma;
}


/* LZMA properties decode.
 */
int g_lzma_props_decode( __GPRO__ unsigned char *lzma_props)
{
  return LzmaProps_Decode( &G_LZMA_P->clzma_props,
   lzma_props, LZMA_PROPS_SIZE);
}


/* Return pointer to global structure member state_lzma.
 */
zvoid *g_lzma_state_lzma_pf( __GPRO)
{
  return (&G_LZMA_P->state_lzma);
}


/* Return value of LZMA MY_VERSION.
 */
char *version_lzma()
{
  return MY_VERSION;
}

/****************************************************************************
 *
 * PPMd+ interface
 *
 ****************************************************************************/

/* Structure declarations. */

/* 7-Zip I/O structure (reduced).
 */
typedef struct
{
  IByteIn p;
  BoolInt extra;
  SRes res;
  struct Globals *pG;                   /* Useless? */
} CByteInToLook;


/* Global structure pointer macro.
 */
# define G_PPMD_P ((struct_ppmd_t *)(G.struct_ppmd_p))


/* Global PPMd structure.
 */
typedef struct
{
  ISzAlloc g_Alloc_ppmd;        /* Memory allocation function structure. */
  CPpmd8 ppmd8;                 /* PPMd8 structure. */
  CByteInToLook szios;          /* 7-Zip-like I/O structure. */
} struct_ppmd_t;


/* 2011-12-24  SMS.
 * 7-ZIP offers memory allocation functions with diagnostics conditional
 * on _SZ_ALLOC_DEBUG: lzma/Alloc.c: MyAlloc(), MyFree().  Using these
 * functions complicates linking with separately conditional LZMA and
 * PPMd support, so it's easier to use plain malloc() and free() here,
 * or else add the diagnostic messages to these Sz* functions, rather
 * than drag lzma/Alloc.c into the picture.  To use the lzma/Alloc.c
 * functions, add
 *    #include "lzma/Alloc.h"
 * above, change malloc() and free() below to MyAlloc() and MyFree(),
 * and add lzma/Alloc.* back to the builders.  (And then solve the other
 * problems.)
 */


/* Functions. */

/* 7-Zip memory alloc+free functions.
 */
zvoid *SzAlloc_ppmd( zvoid *p, size_t size) \
 { p = p; return izu_malloc(size); }

zvoid SzFree_ppmd( zvoid *p, zvoid *address) \
 { p = p; izu_free(address); }


/* Allocate a global PPMd structure.
 */
zvoid *alloc_ppmd()
{
  return izu_malloc( sizeof( struct_ppmd_t));
}


/* Return pointer to global structure I/O member, Bool.
 */
zvoid *g_ppmd_szios_extra_pf( __GPRO)
{
  return (&G_PPMD_P->szios.extra);
}


/* Return pointer to global structure I/O member, SRes.
 */
zvoid *g_ppmd_szios_res_pf( __GPRO)
{
  return (&G_PPMD_P->szios.res);
}


/* Allocate PPMd8 storage.
 */
int g_ppmd8_alloc( __GPRO__ int size)
{
  return Ppmd8_Alloc( &(G_PPMD_P->ppmd8), size, &(G_PPMD_P->g_Alloc_ppmd));
}


/* Return Ppmd8_DecodeSymbol() value.
 */
BoolInt g_ppmd8_decode_symbol( __GPRO)
{
  return Ppmd8_DecodeSymbol( &(G_PPMD_P->ppmd8));
}


/* Free any PPMd8 storage.  (Assume that G_PPMD_P is non-NULL.)
 */
zvoid g_ppmd8_free( __GPRO)
{
  /* Free any PPMd-related dynamic storage.
   * (Note that Ppmd8_Free() does not check for pointer validity.)
   */
  if (G_PPMD_P->ppmd8.Base != NULL)
  {
    Ppmd8_Free( &(G_PPMD_P->ppmd8), &(G_PPMD_P->g_Alloc_ppmd));
  }
}


/* Ppmd8_Init().
 */
void g_ppmd8_init( __GPRO__ unsigned order, unsigned restor)
{
  Ppmd8_Init( &(G_PPMD_P->ppmd8), order, restor);
}


/* Return pointer to global structure member, CPpmd8.
 */
zvoid *g_ppmd8_pf( __GPRO)
{
  return &(G_PPMD_P->ppmd8);
}


/* Miscellaneous preparation for 7-Zip PPMd.  (Do once.)
 */
zvoid g_ppmd8_prep( __GPRO__ Byte p_r_b( zvoid *))
{
  /* Set the 7-Zip alloc+free functions. */
  G_PPMD_P->g_Alloc_ppmd.Alloc = SzAlloc_ppmd;
  G_PPMD_P->g_Alloc_ppmd.Free = SzFree_ppmd;

  /* Construct internal PPMd8 structure. */
  Ppmd8_Construct( &(G_PPMD_P->ppmd8));

  /* Initialize the 7-Zip I/O structure. */
  G_PPMD_P->szios.p.Read = p_r_b;
  G_PPMD_P->szios.extra = False;
  G_PPMD_P->szios.res = SZ_OK;
  G_PPMD_P->szios.pG = &G;
}


/* Return Ppmd8_RangeDec_Init() value.
 *
 * API change after SMS-included
 * v.16.02  MAL 2025-01-08
 */
BoolInt g_ppmd8_range_dec_init( __GPRO)
{
  return Ppmd8_Init_RangeDec( &(G_PPMD_P->ppmd8));
}


/* Return Ppmd8_RangeDec_IsFinishedOK() value.
 */
int g_ppmd8_range_dec_finished_ok( __GPRO)
{
  return Ppmd8_RangeDec_IsFinishedOK( &(G_PPMD_P->ppmd8));
}


/* Set PPMd8 I/O input structure.
 */
zvoid g_ppmd8_stream( __GPRO)
{
  G_PPMD_P->ppmd8.Stream.In = &(G_PPMD_P->szios.p);
}


/* Set PPMd I/O structure members to indicate EOF.
 */
zvoid nextbyte_eof_ppmd( CByteInToLook *szios_p)
{
  szios_p->extra = True;
  szios_p->res = SZ_ERROR_INPUT_EOF;
}


/* Return some 7-Zip and PPMd8 constants.
 */
zvoid ppmd8_consts( unsigned *max, unsigned *min, int *sz_err_dat)
{
  *max = PPMD8_MAX_ORDER;
  *min = PPMD8_MIN_ORDER;
  *sz_err_dat = SZ_ERROR_DATA;
}


/* Return value of SZ_ERROR_DATA.
 */
SRes sz_error_data_ppmd_f()
{
  return SZ_ERROR_DATA;
}


/* Return value of PPMd MY_VERSION.
 */
char *version_ppmd()
{
  return MY_VERSION;
}

/****************************************************************************
 *
 * XZ interface
 *
 ****************************************************************************/

/* XZ global storage structure. */
typedef struct
{
  ISzAlloc g_Alloc_xz;          /* Memory allocation function structure. */
  CLzma2Dec lzma2;              /* Reusable bounded LZMA2 block decoder. */
  int lzma2_allocated;          /* Nonzero if lzma2 buffers are allocated. */
  Byte lzma2_prop;              /* Allocated LZMA2 dictionary prop byte. */
  CXzCheck check;               /* Active block integrity check state. */
  unsigned check_type;          /* Active check type (XZ_CHECK_*). */
  unsigned check_size;          /* Active check digest length in bytes. */
  int block_active;             /* Nonzero while decoding a block. */
  int block_finished;           /* Nonzero once LZMA2 EOS marker reached. */
  int has_in_limit;             /* Nonzero if compressed size is bounded. */
  int has_out_limit;            /* Nonzero if uncompressed size is bounded. */
  UInt64 block_in_seen;         /* Compressed bytes consumed in block. */
  UInt64 block_out_seen;        /* Uncompressed bytes produced in block. */
  UInt64 block_in_limit;        /* Max compressed bytes allowed in block. */
  UInt64 block_out_limit;       /* Max uncompressed bytes allowed in block. */
  CSha256 blocks_sha;           /* Hash of decoded (unpadded, uncomp) pairs. */
  CSha256 index_sha;            /* Hash of Index (unpadded, uncomp) pairs. */
  UInt64 num_total_blocks;      /* Verified blocks in current stream. */
  UInt64 index_records_seen;    /* Index records hashed in current stream. */
} struct_xz_t;

# define G_XZ_P ((struct_xz_t *)G.struct_xz_p)

/* Memory allocation functions for XZ/LZMA2. */
static zvoid *SzAlloc_xz( const struct ISzAlloc *p, size_t size) \
 { p = p; return izu_malloc(size); }

static zvoid SzFree_xz( const struct ISzAlloc *p, zvoid *address) \
 { p = p; izu_free(address); }

/* Hash a canonical little-endian (a, b) 64-bit pair into a SHA-256 context. */
static zvoid xz_hash_u64_pair( CSha256 *sha, UInt64 a, UInt64 b)
{
  Byte buf[16];
  unsigned i;

  for (i = 0; i < 8; i++)
  {
    buf[i] = (Byte)(a & 0xFF);
    a >>= 8;
    buf[i + 8] = (Byte)(b & 0xFF);
    b >>= 8;
  }
  Sha256_Update( sha, buf, sizeof( buf));
}


/* Allocate global XZ storage structure. */
zvoid *alloc_xz()
{
  return izu_malloc( sizeof( struct_xz_t));
}


/* Initialize XZ allocator callbacks, CRC tables, and decoder state. */
zvoid g_xz_prep_alloc_free( __GPRO)
{
  G_XZ_P->g_Alloc_xz.Alloc = SzAlloc_xz;
  G_XZ_P->g_Alloc_xz.Free = SzFree_xz;
  Lzma2Dec_Construct( &G_XZ_P->lzma2);
  G_XZ_P->lzma2_allocated = 0;
  G_XZ_P->lzma2_prop = 0;
  G_XZ_P->check_type = XZ_CHECK_NO;
  G_XZ_P->check_size = 0;
  G_XZ_P->block_active = 0;
  G_XZ_P->block_finished = 0;
  G_XZ_P->has_in_limit = 0;
  G_XZ_P->has_out_limit = 0;
  G_XZ_P->block_in_seen = 0;
  G_XZ_P->block_out_seen = 0;
  G_XZ_P->block_in_limit = 0;
  G_XZ_P->block_out_limit = 0;
  G_XZ_P->num_total_blocks = 0;
  G_XZ_P->index_records_seen = 0;
  CrcGenerateTable();
  Crc64GenerateTable();
}


/* Free LZMA2 dictionary/probability buffers held by the XZ layer. */
zvoid g_xz_free( __GPRO)
{
  if (G_XZ_P != NULL)
  {
    if (G_XZ_P->lzma2_allocated)
    {
      Lzma2Dec_Free( &G_XZ_P->lzma2, &G_XZ_P->g_Alloc_xz);
      G_XZ_P->lzma2_allocated = 0;
    }
    G_XZ_P->block_active = 0;
    G_XZ_P->block_finished = 0;
  }
}


/* Reset per-stream counters and Index verification hashes (reuses LZMA2 buf). */
zvoid g_xz_stream_init( __GPRO)
{
  G_XZ_P->check_type = XZ_CHECK_NO;
  G_XZ_P->check_size = 0;
  G_XZ_P->block_active = 0;
  G_XZ_P->block_finished = 0;
  G_XZ_P->has_in_limit = 0;
  G_XZ_P->has_out_limit = 0;
  G_XZ_P->block_in_seen = 0;
  G_XZ_P->block_out_seen = 0;
  G_XZ_P->block_in_limit = 0;
  G_XZ_P->block_out_limit = 0;
  G_XZ_P->num_total_blocks = 0;
  G_XZ_P->index_records_seen = 0;
  Sha256_Init( &G_XZ_P->blocks_sha);
  Sha256_Init( &G_XZ_P->index_sha);
}


/* Return nonzero iff check_type is one of the four defined XZ check IDs. */
int g_xz_check_supported( unsigned check_type)
{
  switch (check_type)
  {
    case XZ_CHECK_NO:
    case XZ_CHECK_CRC32:
    case XZ_CHECK_CRC64:
    case XZ_CHECK_SHA256:
      return 1;
    default:
      return 0;
  }
}


/* Return digest length in bytes for a supported XZ check type, else 0. */
unsigned g_xz_check_size( unsigned check_type)
{
  switch (check_type)
  {
    case XZ_CHECK_NO:     return 0;
    case XZ_CHECK_CRC32:  return 4;
    case XZ_CHECK_CRC64:  return 8;
    case XZ_CHECK_SHA256: return 32;
    default:              return 0;
  }
}


/* Return active XZ stream/block check type. */
int g_xz_check_type( __GPRO)
{
  return (int)G_XZ_P->check_type;
}


/* Return verified block count in the current stream. */
unsigned g_xz_num_total_blocks( __GPRO)
{
  return (unsigned)G_XZ_P->num_total_blocks;
}


/* Validate an LZMA2 dictionary property byte (0..40) and return dict size. */
int g_xz_lzma2_dict_size( unsigned char prop, zusz_t *dict_size)
{
  UInt32 d;

  if (prop > 40)
    return SZ_ERROR_UNSUPPORTED;

  if (prop == 40)
    d = (UInt32)0xFFFFFFFFUL;
  else
    d = ((UInt32)(2 | (prop & 1))) << (prop / 2 + 11);

  if (dict_size != NULL)
    *dict_size = (zusz_t)d;
  return SZ_OK;
}


/* Compute CRC32 over a complete buffer (requires g_xz_prep_alloc_free). */
unsigned long g_xz_crc32( const unsigned char *buf, size_t len)
{
  return (unsigned long)CrcCalc( buf, len);
}


/* Incrementally update a finalized CRC32 value (start with crc = 0UL). */
unsigned long g_xz_crc32_update( unsigned long crc,
                                 const unsigned char *buf, size_t len)
{
  UInt32 c = (UInt32)crc ^ CRC_INIT_VAL;

  c = CrcUpdate( c, buf, len);
  return (unsigned long)(c ^ CRC_INIT_VAL);
}


/* Begin decoding one bounded LZMA2 Block with live XZ Check accumulation. */
int g_xz_block_init( __GPRO__ unsigned char lzma2_prop,
                     unsigned check_type,
                     zusz_t max_dict_size,
                     int has_in_limit, zusz_t in_limit,
                     int has_out_limit, zusz_t out_limit)
{
  zusz_t dict_size = 0;
  SRes res;

  G_XZ_P->block_active = 0;
  G_XZ_P->block_finished = 0;

  if (!g_xz_check_supported( check_type))
    return SZ_ERROR_UNSUPPORTED;

  res = (SRes)g_xz_lzma2_dict_size( lzma2_prop, &dict_size);
  if (res != SZ_OK)
    return (int)res;

  if (max_dict_size > 0 && dict_size > max_dict_size)
    return SZ_ERROR_MEM;

  if (!G_XZ_P->lzma2_allocated || G_XZ_P->lzma2_prop != (Byte)lzma2_prop)
  {
    if (G_XZ_P->lzma2_allocated)
    {
      Lzma2Dec_Free( &G_XZ_P->lzma2, &G_XZ_P->g_Alloc_xz);
      G_XZ_P->lzma2_allocated = 0;
    }
    res = Lzma2Dec_Allocate( &G_XZ_P->lzma2, (Byte)lzma2_prop,
                             &G_XZ_P->g_Alloc_xz);
    if (res != SZ_OK)
      return (int)res;
    G_XZ_P->lzma2_allocated = 1;
    G_XZ_P->lzma2_prop = (Byte)lzma2_prop;
  }

  Lzma2Dec_Init( &G_XZ_P->lzma2);

  G_XZ_P->check_type = check_type;
  G_XZ_P->check_size = g_xz_check_size( check_type);
  XzCheck_Init( &G_XZ_P->check, check_type);

  G_XZ_P->has_in_limit = (has_in_limit != 0);
  G_XZ_P->has_out_limit = (has_out_limit != 0);
  G_XZ_P->block_in_limit = (UInt64)in_limit;
  G_XZ_P->block_out_limit = (UInt64)out_limit;
  G_XZ_P->block_in_seen = 0;
  G_XZ_P->block_out_seen = 0;
  G_XZ_P->block_active = 1;
  G_XZ_P->block_finished = 0;

  return SZ_OK;
}


/* Decode a chunk of bounded LZMA2 Block data and update the XZ Check. */
int g_xz_block_code( __GPRO__ unsigned char *dst, size_t *dst_len,
                     const unsigned char *src, size_t *src_len,
                     int *block_finished)
{
  SizeT d_len;
  SizeT s_len;
  Byte dummy = 0;
  Byte *d_ptr;
  const Byte *s_ptr;
  ELzmaFinishMode finish_mode = LZMA_FINISH_ANY;
  ELzmaStatus st = LZMA_STATUS_NOT_SPECIFIED;
  SRes res;

  if (dst_len == NULL || src_len == NULL)
    return SZ_ERROR_PARAM;

  if (!G_XZ_P->block_active)
  {
    *dst_len = 0;
    *src_len = 0;
    if (block_finished != NULL)
      *block_finished = 0;
    return SZ_ERROR_PARAM;
  }

  if (G_XZ_P->block_finished)
  {
    *dst_len = 0;
    *src_len = 0;
    if (block_finished != NULL)
      *block_finished = 1;
    return SZ_OK;
  }

  d_len = (SizeT)*dst_len;
  s_len = (SizeT)*src_len;

  if (G_XZ_P->has_in_limit)
  {
    UInt64 in_rem = G_XZ_P->block_in_limit - G_XZ_P->block_in_seen;
    if ((UInt64)s_len > in_rem)
      s_len = (SizeT)in_rem;
  }

  if (G_XZ_P->has_out_limit)
  {
    UInt64 out_rem = G_XZ_P->block_out_limit - G_XZ_P->block_out_seen;
    if ((UInt64)d_len >= out_rem)
    {
      d_len = (SizeT)out_rem;
      finish_mode = LZMA_FINISH_END;
    }
  }

  d_ptr = (d_len > 0) ? (Byte *)dst : &dummy;
  s_ptr = (s_len > 0) ? (const Byte *)src : &dummy;

  res = Lzma2Dec_DecodeToBuf( &G_XZ_P->lzma2, d_ptr, &d_len,
                              s_ptr, &s_len, finish_mode, &st);

  G_XZ_P->block_in_seen += (UInt64)s_len;
  G_XZ_P->block_out_seen += (UInt64)d_len;

  if (d_len > 0)
    XzCheck_Update( &G_XZ_P->check, d_ptr, (size_t)d_len);

  if (res == SZ_OK)
  {
    if (st == LZMA_STATUS_FINISHED_WITH_MARK)
    {
      G_XZ_P->block_finished = 1;
    }
    else if (G_XZ_P->has_out_limit &&
             G_XZ_P->block_out_seen == G_XZ_P->block_out_limit &&
             st == LZMA_STATUS_NOT_FINISHED)
    {
      /* Block attempted to emit output past its declared uncompressed bound. */
      res = SZ_ERROR_DATA;
    }
    else if (G_XZ_P->has_in_limit &&
             G_XZ_P->block_in_seen == G_XZ_P->block_in_limit &&
             d_len == 0 &&
             st == LZMA_STATUS_NEEDS_MORE_INPUT)
    {
      /* Block exhausted its compressed bound without reaching LZMA2 EOS. */
      res = SZ_ERROR_DATA;
    }
  }

  *dst_len = (size_t)d_len;
  *src_len = (size_t)s_len;
  if (block_finished != NULL)
    *block_finished = G_XZ_P->block_finished;

  return (int)res;
}


/* Verify block completion, exact size bounds, and XZ Check digest. */
int g_xz_block_finish( __GPRO__ const unsigned char *expected_check,
                       size_t expected_check_len,
                       zusz_t *in_used, zusz_t *out_used)
{
  Byte digest[XZ_CHECK_SIZE_MAX];

  if (!G_XZ_P->block_active || !G_XZ_P->block_finished)
    return SZ_ERROR_DATA;

  if (G_XZ_P->has_in_limit &&
      G_XZ_P->block_in_seen != G_XZ_P->block_in_limit)
    return SZ_ERROR_DATA;

  if (G_XZ_P->has_out_limit &&
      G_XZ_P->block_out_seen != G_XZ_P->block_out_limit)
    return SZ_ERROR_DATA;

  if (expected_check_len != (size_t)G_XZ_P->check_size)
    return SZ_ERROR_DATA;

  if (G_XZ_P->check_size > 0)
  {
    if (expected_check == NULL)
      return SZ_ERROR_DATA;
    if (!XzCheck_Final( &G_XZ_P->check, digest))
      return SZ_ERROR_UNSUPPORTED;
    if (memcmp( digest, expected_check, (size_t)G_XZ_P->check_size) != 0)
      return SZ_ERROR_CRC;
  }

  if (in_used != NULL)
    *in_used = (zusz_t)G_XZ_P->block_in_seen;
  if (out_used != NULL)
    *out_used = (zusz_t)G_XZ_P->block_out_seen;

  G_XZ_P->num_total_blocks++;
  G_XZ_P->block_active = 0;
  return SZ_OK;
}


/* Record a verified block's (unpadded_size, uncompressed_size) for Index check. */
zvoid g_xz_index_add_block( __GPRO__ zusz_t unpadded_size,
                            zusz_t uncompressed_size)
{
  xz_hash_u64_pair( &G_XZ_P->blocks_sha,
                    (UInt64)unpadded_size, (UInt64)uncompressed_size);
}


/* Record a parsed XZ Index entry for O(1)-memory comparison against blocks. */
zvoid g_xz_index_add_record( __GPRO__ zusz_t unpadded_size,
                             zusz_t uncompressed_size)
{
  xz_hash_u64_pair( &G_XZ_P->index_sha,
                    (UInt64)unpadded_size, (UInt64)uncompressed_size);
  G_XZ_P->index_records_seen++;
}


/* Verify that Index record count and sequence match decoded blocks exactly. */
int g_xz_index_verify( __GPRO)
{
  Byte blocks_dig[32];
  Byte index_dig[32];

  if (G_XZ_P->index_records_seen != G_XZ_P->num_total_blocks)
    return SZ_ERROR_DATA;

  Sha256_Final( &G_XZ_P->blocks_sha, blocks_dig);
  Sha256_Final( &G_XZ_P->index_sha, index_dig);

  if (memcmp( blocks_dig, index_dig, sizeof( blocks_dig)) != 0)
    return SZ_ERROR_DATA;

  return SZ_OK;
}


/* Export 7-Zip status constants needed by the caller (NULL pointers skipped). */
zvoid xz_consts( int *sz_err_mem, int *sz_err_dat,
                 int *sz_err_unsup, int *sz_err_crc)
{
  if (sz_err_mem != NULL)
    *sz_err_mem = SZ_ERROR_MEM;
  if (sz_err_dat != NULL)
    *sz_err_dat = SZ_ERROR_DATA;
  if (sz_err_unsup != NULL)
    *sz_err_unsup = SZ_ERROR_UNSUPPORTED;
  if (sz_err_crc != NULL)
    *sz_err_crc = SZ_ERROR_CRC;
}


/* Return XZ (7-Zip SDK) version string. */
char *version_xz()
{
  return MY_VERSION;
}

#else /* def IZ_7ZIP */

/* Quiet compiler, if no real code. */

static int dummy;

#endif /* def IZ_7ZIP [else] */
