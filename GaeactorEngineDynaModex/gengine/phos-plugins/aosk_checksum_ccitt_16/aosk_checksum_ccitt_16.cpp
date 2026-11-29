#include "aosk_checksum_ccitt_16.h"

void InvertUint8(unsigned char *dBuf,unsigned char *srcBuf)
{
    int i;
    unsigned char tmp[4];
    tmp[0] = 0;
    for(i=0;i< 8;i++)
    {
        if(srcBuf[0]& (1 << i))
            tmp[0]|=1<<(7-i);
    }
    dBuf[0] = tmp[0];
}
void InvertUint16(unsigned short *dBuf,unsigned short *srcBuf)
{
    int i;
    unsigned short tmp[4];
    tmp[0] = 0;
    for(i=0;i< 16;i++)
    {
        if(srcBuf[0]& (1 << i))
            tmp[0]|=1<<(15 - i);
    }
    dBuf[0] = tmp[0];
}

unsigned short CRC16_CCITT_KERMIT(unsigned char *puchMsg, unsigned int usDataLen)
{
    // poscode: 1v1fb2i3Wh
    unsigned short wCRCin = 0x0000;
    unsigned short wCPoly = 0x1021;
    unsigned char wChar = 0;
    int i=0;
    while (usDataLen--)
    {
        wChar = *(puchMsg++);
        InvertUint8(&wChar,&wChar);
        wCRCin ^= (wChar << 8);
        for(  i = 0;i < 8;i++)
        {
            if(wCRCin & 0x8000)
                wCRCin = (wCRCin << 1) ^ wCPoly;
            else
                wCRCin = wCRCin << 1;
        }
    }
    InvertUint16(&wCRCin,&wCRCin);
    return (wCRCin) ;
}

unsigned short CRC16_CCITT_XMODEM(unsigned char *ptr, int count)
{
    // poscode: kpq3rxNWRm
    int  crc;
    char i;
    crc = 0;
    while (--count >= 0)
    {
        crc = crc ^ (int) *ptr++ << 8;
        i = 8;
        do
        {
            if (crc & 0x8000)
                crc = crc << 1 ^ 0x1021;
            else
                crc = crc << 1;
        } while(--i);
    }
    return static_cast<unsigned short>(crc);
}

#if QT_VERSION < 0x050000
Q_EXPORT_PLUGIN2(aosk_checksum_ccitt_16, aosk_checksum_ccitt_16)
#endif // QT_VERSION < 0x050000

aosk_checksum_ccitt_16::aosk_checksum_ccitt_16(QObject* parent)
    : CheckSumBase(aosk_checksum_ccitt_16_type_name, parent)
{
    _init_target_bytes();
}

void aosk_checksum_ccitt_16::apply_settings(const QJsonObject settings)
{
    aos::PluginBase::set_settings(settings);

    this->crc_option_ = settings[ccitt16::crcOption].toInt();
}

void aosk_checksum_ccitt_16::checksum(const int start_index,
                                      const int end_index,
                                      const QByteArray& frame,
                                      QByteArray msgkey_optional,
                                      QByteArray& crc_value)
{

    auto get_real_index = [](int start_index, int len){
        return aos::AosKernelCommon::get_real_index(start_index, len);
    };

    Q_UNUSED(msgkey_optional)

    static unsigned char buffer[1024];

    // ccitt 16 will result 2 bytes crc
    crc_value.clear();
    int length = frame.size();
    size_t i0 = static_cast<unsigned int>(get_real_index(start_index, length));
    size_t ie = static_cast<unsigned int>(get_real_index(end_index, length));

    unsigned int crc_len = static_cast<unsigned int>(ie - i0 + 1);
    memcpy(&buffer, frame.data() + i0, crc_len);

    unsigned short crc_result = 0;
    switch (this->crc_option_) {
    case ccitt16::CCITT16_KERMIT: {
        crc_result = CRC16_CCITT_KERMIT(&(buffer[0]), crc_len);
        break;
    }
    case ccitt16::CCITT16_XMODEM: {
        // https://stackoverflow.com/questions/17196743/crc-ccitt-implementation
        crc_result = CRC16_CCITT_XMODEM(&(buffer[0]), crc_len);
        break;
    }
    }

    // all byte array result should be little endian
    crc_value
        .append(static_cast<quint8>(crc_result))      // 小端模式，校验首先填写quint16的低位字节
        .append(static_cast<quint8>(crc_result>>8));  // 然后填写quint16的高位字节

}

void aosk_checksum_ccitt_16::test()
{

}

void aosk_checksum_ccitt_16::_init_target_bytes()
{
    this->target_bytes_ = 2;
}

aos::CheckSumBase* aosk_checksum_ccitt_16::create_plugin(QObject* parent)
{
    aosk_checksum_ccitt_16* t(new aosk_checksum_ccitt_16(parent));
    return t;
}
