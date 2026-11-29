#include "OriginalByteArray.h"
#include <string.h>
namespace originaldatastoragestd {


inline char toHexUpper(unsigned int value)
{
    return "0123456789ABCDEF"[value & 0xF];
}

inline char toHexLower(unsigned int  value)
{
    return "0123456789abcdef"[value & 0xF];
}

int fromHex(unsigned int  c)
{
    return ((c >= '0') && (c <= '9')) ? int(c - '0') :
           ((c >= 'A') && (c <= 'F')) ? int(c - 'A' + 10) :
           ((c >= 'a') && (c <= 'f')) ? int(c - 'a' + 10) :
           /* otherwise */              -1;
}


OriByteArray remove(OriByteArray &src,long long pos, long long len)
{
    if (len <= 0  || static_cast<unsigned int>(pos) >= static_cast<unsigned int>(src.size()))
    {
        return src;
    }
    if (len >= static_cast<int>(src.size()) - pos) {
        src.resize(static_cast<unsigned long long>(pos));
    } else {
        memmove(src.data() + pos, src.data() + pos + len, src.size() - static_cast<unsigned long long>(pos) - static_cast<unsigned long long>(len));
        src.resize(src.size() - static_cast<unsigned long long>(len));
    }
    return src;
}

OriByteArray toHex(const OriByteArray &src, char separator)
{
    OriByteArray hex;
    if(src.empty())
    {
        return hex;
    }
    unsigned long long length = separator ? (src.size() * 3 - 1) : (src.size() * 2);
    hex.resize(length);
    memset(hex.data(),0,sizeof(char)*length);
    char *hexData = hex.data();
    const unsigned char *data = reinterpret_cast<const unsigned char *>(src.data());
    for (unsigned long long i = 0, j = 0; i < src.size(); ++i)
    {
        hexData[j++] = toHexLower(data[i] >> 4);
        hexData[j++] = toHexLower(data[i] & 0xf);
        if ((separator) && (j < length))
        {
            hexData[j++] = separator;
        }
    }
    return hex;
}

OriByteArray fromHex(const OriByteArray &src)
{
    OriByteArray ret;
    unsigned long long length = (src.size() + 1)/ 2;
    long long lengthtmp = static_cast<long long>(src.size())-1;
    ret.resize(length);
    memset(ret.data(),0,sizeof(char)*length);
    unsigned char *result = reinterpret_cast<unsigned char *>(ret.data()) + ret.size();
    bool odd_digit = true;
    for (long long i = lengthtmp; i >= 0; --i)
    {
        unsigned char ch = static_cast<unsigned char>(src.at(static_cast<unsigned long long>(i)));
        int tmp = fromHex(ch);
        if (tmp == -1)
            continue;
        if (odd_digit) {
            --result;
            *result = static_cast<unsigned char>(tmp);
            odd_digit = false;
        } else {
            *result |= tmp << 4;
            odd_digit = true;
        }
    }

    //remove(ret, 0, result - reinterpret_cast<const unsigned char *>(src.data()));
    return ret;
}



OriByteArray getByteArray(const char *pData, unsigned int iDataLen)
{
    OriByteArray ret;
    if(pData != nullptr && iDataLen != 0)
    {
        ret.resize(iDataLen);
        memcpy(ret.data(),pData,sizeof(char)*iDataLen);
    }
    return ret;
}

bool endwith(const std::string &src, const char *dst)
{
    if(dst == nullptr || src.empty())
    {
        return false;
    }
    unsigned long long  rfd = src.rfind(dst);
    unsigned long long srclen = strlen(src.c_str());
    unsigned long long dstlen = strlen(dst);
    return (rfd == (srclen - dstlen));
}

}



