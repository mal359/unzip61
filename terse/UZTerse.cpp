// Wrapper for TERSE MAL Nov. 18, 2026

#include "TerseInputBuf.h"
#include "TerseOutputBuf.h"

#include <istream>
#include <ostream>
#include <cstddef>
#include <new>
#include <exception>

#include "TerseDecompresser.h"

#ifdef TERSE_SUPPORT

extern "C" {
extern ZCONST char Far InfoMsgTerse[];
extern ZCONST char Far InfoMsgTerseNative[];
}

extern "C" int UZTerse(__GPRO)
{
    uch *buf_ptr;
    std::size_t buf_size;

#if defined(DLL) && !defined(NO_SLIDE_REDIR)
    if (G.redirect_slide) {
        G._wsize = G.redirect_size;
        redirSlide = G.redirect_buffer;
    } else {
        G._wsize = WSIZE;
        redirSlide = slide;
    }
    buf_ptr  = redirSlide;
    buf_size = static_cast<std::size_t>(G._wsize);
#else
    buf_ptr  = slide;
    buf_size = static_cast<std::size_t>(WSIZE);
#endif

    DecompresserOptions opts;
    opts.textMode = false;             // ZIP entries are binary; no EBCDIC/LF

#ifdef REENTRANT
    TerseInputBuf  inbuf(pG);
    TerseOutputBuf outbuf(pG, reinterpret_cast<char *>(buf_ptr), buf_size);
#else
    TerseInputBuf  inbuf;
    TerseOutputBuf outbuf(reinterpret_cast<char *>(buf_ptr), buf_size);
#endif
    std::istream in(&inbuf);
    std::ostream out(&outbuf);

    try {
        auto dec = TerseDecompresser::create(in, out, opts);

        if (uO.tflag && uO.vflag) {
            const TerseHeader &h = dec->header();
            unsigned ver = static_cast<unsigned>(
                static_cast<unsigned char>(h.versionFlag));

            if (ver == 0x01) {
                Info(slide, 0, ((char *)slide, LoadFarString(InfoMsgTerseNative),
                 ver));
            } else {
                Info(slide, 0, ((char *)slide, LoadFarString(InfoMsgTerse),
                 ver,
                 h.spackFlag ? "SPACK" : "PACK",
                 h.variableFlag ? "variable" : "fixed",
                 static_cast<unsigned long>(h.recordLength)));
            }
        }

        dec->decode();
        out.flush();
    } catch (const std::bad_alloc &) {
        return PK_MEM3;
    } catch (const std::exception &) {
        if (outbuf.flushError() != 0)
            return outbuf.flushError();
        return PK_ERR;
    } catch (...) {
        return PK_ERR;
    }

    if (outbuf.flushError() != 0)
        return outbuf.flushError();
    if (!out)
        return PK_DISK;
    if (in.bad())
        return PK_ERR;

    return PK_OK;
}

#endif /* def TERSE_SUPPORT */