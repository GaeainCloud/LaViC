#include <QCoreApplication>
#include "GaeaComm.h"
#include "ConnectionGraph.h"

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);
    // 读取A-alpha-B信息，实现收发双方无线通信物理层的构建
    // 构造通信网络连接拓扑
    // 参看总体方案中的静态路由表刷新
    /**
     *
        {
            "nodes" : [
            {"nodeSig" : "agnt_88AC3EF5A14806BD", "nodeCanRelay":false},
            {"nodeSig" : "agnt_5CC74B13CF31CFF2", "nodeCanRelay":true},
            {"nodeSig" : "agnt_E5533A2D38ABA9F3", "nodeCanRelay":false},
            {"nodeSig" : "agnt_B4B1F2D3D78CD40C", "nodeCanRelay":false},
            {"nodeSig" : "agnt_0390115CE5D01FB9", "nodeCanRelay":false},
            {"nodeSig" : "agnt_54230946FFCF037A", "nodeCanRelay":false},
            {"nodeSig" : "agnt_09529CDC544C7B63", "nodeCanRelay":false},
            {"nodeSig" : "agnt_498632324C179F53", "nodeCanRelay":true}
            ],
            "edges" : [
                {
                    "n1" : "agnt_88AC3EF5A14806BD",
                    "n2" : "agnt_E5533A2D38ABA9F3",
                    "positive" : {
                        "modsig" : "",
                        "snr" : 98.0,
                        "bandwidth" : 12.0,
                        "vardefs" : [],
                        "varpools" : []
                    },
                    "negative" : {
                        "modsig" : "",
                        "snr" : 98.0,
                        "bandwidth" : 12.0,
                        "vardefs" : [],
                        "varpools" : []
                    },
                    "linkStatus" : 1
                },
                {
                    "n1" : "agnt_88AC3EF5A14806BD",
                    "n2" : "agnt_0390115CE5D01FB9",
                    "positive" : {
                        "modsig" : "",
                        "snr" : 98.0,
                        "bandwidth" : 12.0,
                        "vardefs" : [],
                        "varpools" : []
                    },
                    "negative" : {
                        "modsig" : "",
                        "snr" : 98.0,
                        "bandwidth" : 12.0,
                        "vardefs" : [],
                        "varpools" : []
                    },
                    "linkStatus" : 1
                },
                {
                    "n1" : "agnt_88AC3EF5A14806BD",
                    "n2" : "agnt_09529CDC544C7B63",
                    "positive" : {
                        "modsig" : "",
                        "snr" : 98.0,
                        "bandwidth" : 12.0,
                        "vardefs" : [],
                        "varpools" : []
                    },
                    "negative" : {
                        "modsig" : "",
                        "snr" : 98.0,
                        "bandwidth" : 12.0,
                        "vardefs" : [],
                        "varpools" : []
                    },
                    "linkStatus" : 0
                }
            ]
        }
     *
     */
    return a.exec();
}
