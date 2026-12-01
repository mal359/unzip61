// Wrapper for TERSE MAL Nov. 18, 2026

#ifndef TERSE_INPUT_BUF_H
#define TERSE_INPUT_BUF_H

#include <cstddef>
#include <streambuf>

#ifndef UNZIP_INTERNAL
# define UNZIP_INTERNAL
#endif
extern "C" {
#include "../unzip.h"
}

class TerseInputBuf : public std::streambuf
{
public:
#ifdef REENTRANT
    explicit TerseInputBuf(Uz_Globs *g) : pG(g)
#else
    TerseInputBuf()
#endif
    {
        defer_leftover_input(__G);

#ifdef IZ_CRYPT_ANY
        if (G.pInfo->encrypted && G.incnt > 0) {
# ifdef IZ_CRYPT_AES_WG
            if (G.lrec.compression_method == AESENCRED) {
                int n = IZ_MIN(G.incnt, (long)G.ucsize_aes);
                fcrypt_decrypt(G.inptr, n, G.zcx);
                G.ucsize_aes -= n;
            } else
# endif
            {
# ifdef IZ_CRYPT_TRAD
                uch *p;
                int n;
                for (n = G.incnt, p = G.inptr; n--; p++)
                    zdecode(*p);
# endif
            }
        }
#endif

        exposeCurrentBuffer();
    }

    ~TerseInputBuf() override
    {
        if (gptr() < egptr()) {
            std::ptrdiff_t left = egptr() - gptr();
            G.inptr -= left;
            G.incnt += static_cast<int>(left);
        }
        undefer_input(__G);
    }

    TerseInputBuf(const TerseInputBuf &) = delete;
    TerseInputBuf &operator=(const TerseInputBuf &) = delete;

protected:
    int_type underflow() override
    {
        if (gptr() < egptr())
            return traits_type::to_int_type(*gptr());

        if (G.csize <= 0L || fillinbuf(__G) <= 0) {
            setg(nullptr, nullptr, nullptr);
            return traits_type::eof();
        }

        exposeCurrentBuffer();
        return traits_type::to_int_type(*gptr());
    }

private:
    void exposeCurrentBuffer()
    {
        if (G.incnt > 0) {
            char *base = reinterpret_cast<char *>(G.inptr);
            setg(base, base, base + G.incnt);
            G.inptr += G.incnt;
            G.incnt = 0;
        } else {
            setg(nullptr, nullptr, nullptr);
        }
    }

#ifdef REENTRANT
    Uz_Globs *pG;
#endif
};

#endif /* ndef TERSE_INPUT_BUF_H */