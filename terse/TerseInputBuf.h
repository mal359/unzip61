// Wrapper for TERSE MAL Nov. 18, 2026

#ifndef TERSE_INPUT_BUF_H
#define TERSE_INPUT_BUF_H
#include <streambuf>

extern "C" {
#include "../unzip.h"
}

class TerseInputBuf : public std::streambuf
{
public:
#ifdef REENTRANT
    explicit TerseInputBuf(__GPRO) : pG(pG) {}
#else
    TerseInputBuf() = default;
#endif

protected:
    int_type underflow() override
    {
        int b = NEXTBYTE;
        if (b == EOF)
            return traits_type::eof();
        buf_ = static_cast<char>(b);
        setg(&buf_, &buf_, &buf_ + 1);
        return traits_type::to_int_type(buf_);
    }

private:
#ifdef REENTRANT
    Uz_Globs *pG;
#endif
    char buf_ = 0;
};
#endif