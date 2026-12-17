/*
  Copyright (c) 1990-2026 Info-ZIP.  All rights reserved.

  See the accompanying file LICENSE, version 2009-Jan-02 or later
  (the contents of which are also included in unzip.h) for terms of use.
  If, for some reason, all these files are missing, the Info-ZIP license
  also may be found at:  ftp://ftp.info-zip.org/pub/infozip/license.html
*/
/* 
 * Consolidated 7-Zip interface.  MAL 2026-12-01
 */

#ifndef __IF_7ZIP_H
# define __IF_7ZIP_H

char *version_7zip( void);


/* Function prototypes for LZMA interface functions. */

zvoid *alloc_lzma();

zvoid  g_lzma_free( __GPRO);
zvoid *g_lzma_state_lzma_pf( __GPRO);
zvoid *g_lzma_state_lzma_probs_vf( __GPRO);
int    g_lzma_clzma_props_lc_vf( __GPRO);
int    g_lzma_clzma_props_lp_vf( __GPRO);
int    g_lzma_clzma_props_pb_vf( __GPRO);
int    g_lzma_clzma_props_dicsize_vf( __GPRO);
zvoid  g_lzma_prep_alloc_free( __GPRO);
int    g_lzma_construct_allocate( __GPRO__ unsigned char *lzma_props);
int    g_lzma_props_decode( __GPRO__ unsigned char *lzma_props);
zvoid  g_lzma_dec_init( __GPRO);


/* Function prototypes for PPMd+ interface functions. */

zvoid *alloc_ppmd();

zvoid  g_alloc_ppmd_set( __GPRO);

zvoid *g_ppmd_alloc_ppmd_pf( __GPRO);
zvoid  g_ppmd_io( __GPRO__ zvoid *);
zvoid *g_ppmd_szios_extra_pf( __GPRO);
zvoid *g_ppmd_szios_res_pf( __GPRO);

int    g_ppmd8_alloc( __GPRO__ int);
zvoid *g_ppmd8_construct( __GPRO);
int    g_ppmd8_decode_symbol( __GPRO);
zvoid  g_ppmd8_free( __GPRO);
zvoid  g_ppmd8_init( __GPRO__ unsigned order, unsigned restor);
zvoid *g_ppmd8_pf( __GPRO);
zvoid  g_ppmd8_prep( __GPRO__ unsigned char (zvoid *));
int    g_ppmd8_range_dec_finished_ok( __GPRO);
int    g_ppmd8_range_dec_init( __GPRO);
zvoid *g_ppmd8_stream( __GPRO);

zvoid  nextbyte_eof_ppmd( zvoid *);
zvoid  ppmd8_consts( unsigned *max, unsigned *min, int *sz_err_dat);


/* Function prototypes for XZ interface functions. */

zvoid *alloc_xz OF((void));
zvoid g_xz_free OF((__GPRO));
zvoid g_xz_prep_alloc_free OF((__GPRO));
zvoid *g_xz_state_xz_pf OF((__GPRO));
int g_xz_unpacker_code OF((__GPRO__ unsigned char *dest, size_t *dest_len,
                           const unsigned char *src, size_t *src_len,
                           int src_finished, int finish_mode, int *status));
unsigned long long g_xz_unpacker_extra_size OF((__GPRO));
zvoid g_xz_unpacker_init OF((__GPRO));
int g_xz_unpacker_is_stream_finished OF((__GPRO));
zvoid xz_unpacker_consts OF((int *sz_ok, int *sz_err_mem,
                             int *sz_err_dat, int *sz_err_crc,
                             int *sz_err_unsup, int *sz_err_param,
                             int *sz_err_in_eof, int *sz_err_out_eof,
                             int *sz_err_archive, int *sz_err_no_archive,
                             int *fin_any, int *fin_end,
                             int *st_fin_mark, int *st_need_in));

#endif /* ndef __IF_7ZIP_H */