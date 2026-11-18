// Wrapper for TERSE MAL Nov. 18, 2026

#include "TerseInputBuf.h"
#include "TerseOutputBuf.h"

#include <istream>
#include <ostream>
#include <cstddef>
#include <new>
#include <exception>

#include "TerseDecompresser.h"

extern "C" {
extern ZCONST char Far InfoMsgTerse[];
}

extern "C" int UZTerse(__G)
{
    uch *buf_ptr;
    int  buf_size;

#if defined(DLL) && !defined(NO_SLIDE_REDIR)
    if (G.redirect_slide) {
        G._wsize = G.redirect_size;
        redirSlide = G.redirect_buffer;
    } else {
        G._wsize = WSIZE;
        redirSlide = slide;
    }
    buf_ptr  = redirSlide;
    buf_size = G._wsize;
#else
    buf_ptr  = slide;
    buf_size = WSIZE;
#endif

    DecompresserOptions opts;
    opts.textMode = false;             // ZIP entries are binary; no EBCDIC/LF

#ifdef REENTRANT
    TerseInputBuf  inbuf(pG);
    TerseOutputBuf outbuf(pG, reinterpret_cast<char *>(buf_ptr),
                          static_cast<std::size_t>(buf_size));
#else
    TerseInputBuf  inbuf;
    TerseOutputBuf outbuf(reinterpret_cast<char *>(buf_ptr),
                          static_cast<std::size_t>(buf_size));
#endif
    std::istream in(&inbuf);
    std::ostream out(&outbuf);

    try {
        auto dec = TerseDecompresser::create(in, out, opts);

        if (uO.tflag && uO.vflag) {
            const TerseHeader &h = dec->header();
            Info(slide, 0, ((char *)slide, LoadFarString(InfoMsgTerse),
             (unsigned)h.versionFlag,
             (h.versionFlag == 0x01) ? "native"
                                     : (h.spackFlag ? "SPACK" : "PACK"),
             h.variableFlag ? "variable" : "fixed",
             (unsigned long)h.recordLength));
        }

        dec->decode();
    } catch (const std::bad_alloc &) {
        return PK_MEM3;
    } catch (const std::exception &) {
        return PK_ERR;
    }

    return PK_OK;
}
