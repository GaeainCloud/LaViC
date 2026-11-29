#ifndef COMMSTACKGLOBALS_H
#define COMMSTACKGLOBALS_H

#include <QByteArray>
#include <tuple>
#include <QString>
#include <QList>
#include <stdint.h>

namespace cmmstk {

typedef quint64 CommStackAgentIdType;
typedef QString CommStackUsage;





#pragma pack(1)
struct tagTest
{
    uint32_t param1;
    uint32_t param2;
    uint32_t param3;
    uint64_t param4;
    double param5;
};
#pragma pack()

typedef struct tagCommStackFrameElement
{
    QString engine_keyed_name;
    QString frameHexTxt;

    float snr;  // 信噪比
    float sinr; // 信干比
    std::vector<int> ref_bits;
    std::vector<float> ref_symbols;

    float ber;
    float fer;

    CommStackAgentIdType  fromAgentId;
    CommStackUsage  fromUsage;

    typedef struct tagTargetAgentIdUsage
    {
        CommStackAgentIdType  toAgentId;
        CommStackUsage  toUsages;
    }TargetAgentIdUsage;

    QList<tagTargetAgentIdUsage> toAgentId_toUsages;
    uint64_t m_frame_timestamp;
    uint64_t m_frame_index;
}CommStackFrameElement;

enum CommStackEventType {
    CommStackNoError  = 00000,
    CommStackDlkError = 10000,
    CommStackNwkError = 20000,
    CommStackNwkRoute = 20001,
    CommStackTsfError = 30000,
    CommStackAppError = 40000,
    CommStackUndefinedError = 99999
};

struct CommStackMetrics {

    double ErrorRate = 0.0;
    CommStackEventType error_;
    QString error_msg_;

};

}

#endif // COMMSTACKGLOBALS_H
