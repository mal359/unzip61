// Wrapper for TERSE MAL Nov. 18, 2026

#ifndef TERSE_OUTPUT_BUF_H
#define TERSE_OUTPUT_BUF_H

#include <streambuf>
#include <cstddef>

extern "C" {
#include "../unzip.h"
}

class TerseOutputBuf : public std::streambuf
{
public:
#ifdef REENTRANT
    TerseOutputBuf(Uz_Globs *pG_, char *buf, std::size_t size)
        : pG(pG_)
    {
        setp(buf, buf + size);
    }
#else
    TerseOutputBuf(char *buf, std::size_t size)
    {
        setp(buf, buf + size);
    }
#endif

protected:
    int_type overflow(int_type c) override
    {
        if (c != traits_type::eof()) {
            if (pptr() == epptr() && sync() != 0)
                return traits_type::eof();
            *pptr() = static_cast<char>(c);
            pbump(1);
        }
        return c;
    }

    int sync() override
    {
        if (pbase() < pptr()) {
            std::size_t n = static_cast<std::size_t>(pptr() - pbase());
            if (flush(__G__ reinterpret_cast<uch *>(pbase()), (long)n, 0) != 0)
                return -1;
            setp(pbase(), epptr());
        }
        return 0;
    }

private:
#ifdef REENTRANT
    Uz_Globs *pG;
#endif
};

#endif