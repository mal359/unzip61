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
 *
 *---------------------------------------------------------------------------
 *
 * XZ interface functions.
 *
 *   SzAlloc_xz()
 *   SzFree_xz()
 *
 *   alloc_xz()
 *   g_xz_free()
 *   g_xz_prep_alloc_free()
 *   g_xz_state_xz_pf()
 *   g_xz_unpacker_code()
 *   g_xz_unpacker_extra_size()
 *   g_xz_unpacker_init()
 *   g_xz_unpacker_is_stream_finished()
 *   xz_unpacker_consts()
 *
 */


#define UNZIP_INTERNAL
#include "unzip.h"              /* Get IZ_7ZIP right first. */

#ifdef IZ_7ZIP

# include "szip/CpuArch.h"
# include "szip/SzCrc.h"
# include "szip/SzTypes.h"
# include "szip/SzVersion.h"
# include "szip/LzmaDec.h"
# include "szip/Ppmd8.h"
# include "szip/Xz.h"
# include "szip/XzCrc64.h"

/* Return 7-Zip SDK version string. */
char *version_7zip()
{
  return MY_VERSION;
}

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
zvoid *SzAlloc_ppmd( const struct ISzAlloc *p, size_t size) \
 { p = p; return izu_malloc(size); }

zvoid SzFree_ppmd( const struct ISzAlloc *p, zvoid *address) \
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

/****************************************************************************
 *
 * XZ interface
 *
 ****************************************************************************/

/* Structure declarations. */

/* Global structure pointer macro.
 */
# define G_XZ_P ((struct_xz_t *)(G.struct_xz_p))


/* Global XZ structure.
 */
typedef struct
{
  ISzAlloc g_Alloc_xz;          /* Memory allocation function structure. */
  CXzUnpacker state_xz;         /* XZ context. */
} struct_xz_t;


/* Functions. */

/* 7-Zip memory alloc+free functions.
 */
static zvoid *SzAlloc_xz( const struct ISzAlloc *p, size_t size) \
 { p = p; return izu_malloc(size); }

static zvoid SzFree_xz( const struct ISzAlloc *p, zvoid *address) \
 { p = p; izu_free(address); }


/* Allocate a global XZ structure.
 */
zvoid *alloc_xz( void)
{
  return izu_malloc( sizeof( struct_xz_t));
}


/* Free any XZ storage.  (Safe if G_XZ_P is NULL.)
 */
zvoid g_xz_free( __GPRO)
{
  if (G_XZ_P != NULL)
  {
    XzUnpacker_Free( &G_XZ_P->state_xz);
  }
}


/* Set alloc+free functions, construct XZ unpacker, and init CRC tables.
 */
zvoid g_xz_prep_alloc_free( __GPRO)
{
  /* Set the 7-Zip alloc+free functions. */
  G_XZ_P->g_Alloc_xz.Alloc = SzAlloc_xz;
  G_XZ_P->g_Alloc_xz.Free = SzFree_xz;

  /* Construct internal XZ unpacker structure. */
  XzUnpacker_Construct( &G_XZ_P->state_xz, &G_XZ_P->g_Alloc_xz);

  /* Ensure 7-Zip CRC32/CRC64 tables are initialized for XZ checks. */
  CrcGenerateTable();
  Crc64GenerateTable();
}


/* Return pointer to global structure member state_xz.
 */
zvoid *g_xz_state_xz_pf( __GPRO)
{
  return (&G_XZ_P->state_xz);
}


/* Decode a chunk of XZ stream data.
 */
int g_xz_unpacker_code( __GPRO__ Byte *dest, SizeT *dest_len,
                        const Byte *src, SizeT *src_len,
                        int src_finished, int finish_mode, int *status)
{
  ECoderStatus st = CODER_STATUS_NOT_SPECIFIED;
  SRes res;

  /* Pass &st because 7-Zip's XzUnpacker_Code() dereferences status
   * unconditionally; callers may pass status == NULL.
   */
  res = XzUnpacker_Code( &G_XZ_P->state_xz, dest, dest_len,
                         src, src_len, src_finished,
                         (ECoderFinishMode)finish_mode, &st);
  if (status != NULL)
    *status = (int)st;

  return (int)res;
}


/* Return trailing unconsumed bytes remaining after XZ stream end.
 */
UInt64 g_xz_unpacker_extra_size( __GPRO)
{
  return XzUnpacker_GetExtraSize( &G_XZ_P->state_xz);
}


/* XZ unpacker initialize.
 */
zvoid g_xz_unpacker_init( __GPRO)
{
  XzUnpacker_Init( &G_XZ_P->state_xz);
}


/* Return nonzero if the XZ stream reached a valid Stream Footer.
 */
BoolInt g_xz_unpacker_is_stream_finished( __GPRO)
{
  return XzUnpacker_IsStreamWasFinished( &G_XZ_P->state_xz);
}


/* Return 7-Zip and XZ unpacker constants (NULL pointers skipped).
 */
zvoid xz_unpacker_consts( int *sz_ok, int *sz_err_mem,
                          int *sz_err_dat, int *sz_err_crc,
                          int *sz_err_unsup, int *sz_err_param,
                          int *sz_err_in_eof, int *sz_err_out_eof,
                          int *sz_err_archive, int *sz_err_no_archive,
                          int *fin_any, int *fin_end,
                          int *st_fin_mark, int *st_need_in)
{
  if (sz_ok != NULL)              *sz_ok = SZ_OK;
  if (sz_err_mem != NULL)         *sz_err_mem = SZ_ERROR_MEM;
  if (sz_err_dat != NULL)         *sz_err_dat = SZ_ERROR_DATA;
  if (sz_err_crc != NULL)         *sz_err_crc = SZ_ERROR_CRC;
  if (sz_err_unsup != NULL)       *sz_err_unsup = SZ_ERROR_UNSUPPORTED;
  if (sz_err_param != NULL)       *sz_err_param = SZ_ERROR_PARAM;
  if (sz_err_in_eof != NULL)      *sz_err_in_eof = SZ_ERROR_INPUT_EOF;
  if (sz_err_out_eof != NULL)     *sz_err_out_eof = SZ_ERROR_OUTPUT_EOF;
  if (sz_err_archive != NULL)     *sz_err_archive = SZ_ERROR_ARCHIVE;
  if (sz_err_no_archive != NULL)  *sz_err_no_archive = SZ_ERROR_NO_ARCHIVE;
  if (fin_any != NULL)            *fin_any = (int)CODER_FINISH_ANY;
  if (fin_end != NULL)            *fin_end = (int)CODER_FINISH_END;
  if (st_fin_mark != NULL)        *st_fin_mark = (int)CODER_STATUS_FINISHED_WITH_MARK;
  if (st_need_in != NULL)         *st_need_in = (int)CODER_STATUS_NEEDS_MORE_INPUT;
}

#else /* def IZ_7ZIP */

/* Quiet compiler, if no real code. */

static int dummy;

#endif /* def IZ_7ZIP [else] */
