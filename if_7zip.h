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

char  *version_lzma();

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
char  *version_ppmd();

/* Function prototypes for XZ interface functions. */
zvoid *alloc_xz( void);
zvoid g_xz_prep_alloc_free( __GPRO);
zvoid g_xz_free( __GPRO);
zvoid g_xz_stream_init( __GPRO);
int g_xz_check_supported( unsigned check_type);
unsigned g_xz_check_size( unsigned check_type);
int g_xz_check_type( __GPRO);
unsigned g_xz_num_total_blocks( __GPRO);
int g_xz_lzma2_dict_size( unsigned char prop, zusz_t *dict_size);
unsigned long g_xz_crc32( const unsigned char *buf, size_t len);
unsigned long g_xz_crc32_update( unsigned long crc,
                                 const unsigned char *buf, size_t len);
int g_xz_block_init( __GPRO__ unsigned char lzma2_prop,
                     unsigned check_type,
                     zusz_t max_dict_size,
                     int has_in_limit, zusz_t in_limit,
                     int has_out_limit, zusz_t out_limit);
int g_xz_block_code( __GPRO__ unsigned char *dst, size_t *dst_len,
                     const unsigned char *src, size_t *src_len,
                     int *block_finished);
int g_xz_block_finish( __GPRO__ const unsigned char *expected_check,
                       size_t expected_check_len,
                       zusz_t *in_used, zusz_t *out_used);
zvoid g_xz_index_add_block( __GPRO__ zusz_t unpadded_size,
                            zusz_t uncompressed_size);
zvoid g_xz_index_add_record( __GPRO__ zusz_t unpadded_size,
                             zusz_t uncompressed_size);
int g_xz_index_verify( __GPRO);
zvoid xz_consts( int *sz_err_mem, int *sz_err_dat,
                 int *sz_err_unsup, int *sz_err_crc);
char *version_xz( void);

#endif /* ndef __IF_7ZIP_H */