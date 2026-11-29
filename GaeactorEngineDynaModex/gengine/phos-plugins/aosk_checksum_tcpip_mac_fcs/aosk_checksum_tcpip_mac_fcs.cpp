#include "aosk_checksum_tcpip_mac_fcs.h"
#include <QtEndian>

//#ifdef _WIN32
//#include <winsock.h>
//#else
//#include <arpa/inet.h>
//#endif

#if QT_VERSION < 0x050000
Q_EXPORT_PLUGIN2(aosk_checksum_tcpip_mac_fcs, aosk_checksum_tcpip_mac_fcs)
#endif // QT_VERSION < 0x050000

aosk_checksum_tcpip_mac_fcs::aosk_checksum_tcpip_mac_fcs(QObject* parent)
    : CheckSumBase(aosk_checksum_tcpip_mac_fcs_type_name, parent)
{
    FCS_gen_normal_table(Table2);
    _init_target_bytes();
}

void aosk_checksum_tcpip_mac_fcs::checksum(const int start_index,
                                 const int end_index,
                                 const QByteArray& frame,
                                 QByteArray msgkey_optional,
                                 QByteArray& crc_value)
{
    Q_UNUSED(msgkey_optional)

    auto get_real_index = [](int start_index, int len){
        return aos::AosKernelCommon::get_real_index(start_index, len);
    };

    int len = frame.size();
    if (len <= 0) return;
    int start = get_real_index(start_index, len);
    int end = get_real_index(end_index, len); // end index included
    int parse_len = end - start + 1;
    if (parse_len <= 0) return;
    QByteArray frame_segment = frame.mid(start, parse_len);
    unsigned int crc = CalcFCS(reinterpret_cast<unsigned char*>(frame_segment.data()), parse_len);
    crc_value = QByteArray(reinterpret_cast<char*>(&crc), sizeof (unsigned int));
}

void aosk_checksum_tcpip_mac_fcs::test()
{

}

void aosk_checksum_tcpip_mac_fcs::_init_target_bytes()
{
    this->target_bytes_ = 4;
}

unsigned int aosk_checksum_tcpip_mac_fcs::FCS_Reflect(unsigned int ref, unsigned char ch)
{
//    int i;
//    unsigned int value = 0;
//    for( i = 1; i < ( ch + 1 ); i++ )
//    {
//    if( ref & 1 )
//    value |= 1 << ( ch - i );
//    ref >>= 1;
//    }
//    return value;

    int i;
    unsigned int value = 0;
    for( i = 1; i < ( ch + 1 ); i++ )
    {
        if( ref & 1 )
            value |= 1 << ( ch - i );
        ref >>= 1;
    }
    return value;
}

void aosk_checksum_tcpip_mac_fcs::FCS_gen_normal_table(unsigned int *table)
{
//    unsigned int gx = 0x04c11db7;
//    unsigned int temp,crc;
//    for(int i = 0; i <= 0xFF; i++)
//    {
//        temp=FCS_Reflect(i, 8);
//        table[i]= temp<< 24;
//        for (int j = 0; j < 8; j++)
//        {
//            unsigned long int t1,t2;
//            unsigned long int flag=table[i]&0x80000000;
//            t1=(table[i] << 1);
//            if(flag==0)
//                t2=0;
//            else
//                t2=gx;
//            table[i] =t1^t2 ;
//        }
//        crc=table[i];
//        table[i] = FCS_Reflect(table[i], 32);
//    }

    unsigned int gx = 0x04c11db7;
    unsigned int temp,crc;
    for(int i = 0; i <= 0xFF; i++) {
        temp=FCS_Reflect(i, 8);
        table[i]= temp<< 24;
        for (int j = 0; j < 8; j++) {
            unsigned long int t1,t2;
            unsigned long int flag=table[i]&0x80000000;
            t1=(table[i] << 1);
            if(flag==0)
                t2=0;
            else
                t2=gx;
            table[i] =t1^t2 ;
        }
        crc=table[i];
        table[i] = FCS_Reflect(table[i], 32);
    }
}

unsigned int aosk_checksum_tcpip_mac_fcs::CalcFCS(unsigned char *data, int len)
{
//    unsigned int crc = 0xffffffff;
//    unsigned char *p = data;
//    int i;
//    for(i=0; i <len; i++)
//    crc = this->Table2[( crc ^( *(p+i)) ) & 0xff] ^ (crc >> 8);
//    crc = ~htonl(crc);
////    crc = qToBigEndian<unsigned int>(crc);
//    return crc;

    unsigned int crc = 0xffffffff;
    unsigned char *p = data;
    int i;
    for(i=0; i <len; i++)
        crc = Table2[( crc ^( *(p+i)) ) & 0xff] ^ (crc >> 8);
    //    crc = ~htonl(crc);
//    crc = ~qToBigEndian<unsigned int>(crc);
    crc = ~crc;
    return crc;
}

aos::CheckSumBase* aosk_checksum_tcpip_mac_fcs::create_plugin(QObject* parent)
{
    aosk_checksum_tcpip_mac_fcs* t(new aosk_checksum_tcpip_mac_fcs(parent));
    return t;
}
