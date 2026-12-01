// Wrapper for TERSE MAL Nov. 18, 2026

#ifndef TERSE_OUTPUT_BUF_H
#define TERSE_OUTPUT_BUF_H

#include <cstddef>
#include <streambuf>

#ifndef UNZIP_INTERNAL
# define UNZIP_INTERNAL
#endif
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

    TerseOutputBuf(const TerseOutputBuf &) = delete;
    TerseOutputBuf &operator=(const TerseOutputBuf &) = delete;

    int flushError() const { return flush_err_; }

protected:
    int_type overflow(int_type c) override
    {
        if (flush_err_ != 0)
            return traits_type::eof();

        if (c == traits_type::eof())
            return (sync() == 0) ? traits_type::not_eof(c) : traits_type::eof();

        if (pptr() == epptr()) {
            if (sync() != 0 || pptr() == epptr())
                return traits_type::eof();
        }

        *pptr() = traits_type::to_char_type(c);
        pbump(1);
        return c;
    }

    int sync() override
    {
        if (flush_err_ != 0)
            return -1;

        if (pbase() < pptr()) {
            std::size_t n = static_cast<std::size_t>(pptr() - pbase());
            int err = flush(__G__ reinterpret_cast<uch *>(pbase()),
                            static_cast<ulg>(n), 0);
            setp(pbase(), epptr());
            if (err != 0) {
                flush_err_ = err;
                return -1;
            }
        }
        return 0;
    }

private:
#ifdef REENTRANT
    Uz_Globs *pG;
#endif
    int flush_err_ = 0;
};

#endif /* ndef TERSE_OUTPUT_BUF_H */