#ifndef AOS_KERNEL_GLOBAL_COMMON_H
#define AOS_KERNEL_GLOBAL_COMMON_H

#include <iostream>
#include <sstream>
#include <random>
#include <chrono>

#include <QDebug>
#include <QObject>
#include <QString>
#include <QLatin1String>

#include <QTextStream>
#include <QPluginLoader>
#include <QFileInfo>
#include <QFile>
#include <QDir>
#include <QCoreApplication>

#include <QRegularExpression>

// containers
#include <QVector>
#include <QList>
#include <QSet>
#include <QQueue>
#include <QSet>

//#include <QState>
//#include <QStateMachine>
//#include <QSignalTransition>
//#include <QFinalState>

#include <QBitArray>

// thread
#include <QTimer>
#include <QDateTime>
#include <QElapsedTimer>

#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QJsonDocument>

#include <QLocale>

#include <QCborMap>
#include <QCborArray>
#include <QCborValue>
#include <QCborStreamWriter>
#include <QCborStreamReader>

// networks
#include <QtWebSockets/QWebSocketServer>
#include <QtWebSockets/QtWebSockets>

#include <QThread>
#include "aos_kernel_global_base.h"
namespace aos {

DECLARE_CONSTANT_QSTRING(REGEX_COMMON_KEYWORD,"^[a-zA-Z_][a-zA-Z0-9_]+$")
DECLARE_CONSTANT_QSTRING(REGEX_COMMON_KEYWORD_INITIAL_CAPITAL_LETTER, "^[A-Z][a-zA-Z0-9_]+$")
DECLARE_CONSTANT_QSTRING(REGEX_COMMON_KEYWORD_INITIAL_LOWER_LETTER, "^[a-z][a-zA-Z0-9_]+$")
DECLARE_CONSTANT_QSTRING(REGEX_COMMON_KEYWORD_INITIAL_LETTER, "^[a-zA-Z][a-zA-Z0-9_]+$")

DECLARE_CONSTANT_QSTRING(INDICES_SEPARATED_BY_COMMA_REGEX, "^[0-9]+(,[0-9]+)*$")
DECLARE_CONSTANT_QSTRING(HEX_SEPARATED_BY_COMMA_REGEX , "^[0-9a-fA-F]+(,[0-9a-fA-F]+)*$")
const int FRAME_LENGTH_FIXED_DISABLED = -1;
const int FRAME_DEFAULT_FIXED_LENGTH = 20;


// 8字符宽度的随机字符串
const int KernelInstanceSerialNumberWidth = 7;
DECLARE_CONSTANT_QSTRING(idsn_regex ,"^_[A-Za-z0-9]{5}$")
DECLARE_CONSTANT_QSTRING(idsn_regex2, "^E[0-9]{7}$")
typedef QString KernelInstanceSerialNumber;
//        kernelkey --> idsns assigned to the kernelkey
typedef QMap<QString, QList<aos::KernelInstanceSerialNumber>> IdsnArrangementMap;
typedef QMap<aos::KernelInstanceSerialNumber, QUrl> IdsnUrlMap;
struct InstanceContextCommon {
    KernelInstanceSerialNumber idsn;
};

DECLARE_CONSTANT_QSTRING(refport_mmkv_db,"refport_mmkv_db")

DECLARE_CONSTANT_QSTRING(shared_memory_blockname,"CampHostIdsnKeysBlock")
DECLARE_CONSTANT_QSTRING(shared_memory_idsnkeys,"CampHostIdsnKeys")
DECLARE_CONSTANT_QSTRING(shared_memory_kernelstatepool,"kernelstatepool")

DECLARE_CONSTANT_QSTRING(refport_key,"refportKey")
DECLARE_CONSTANT_QSTRING(refport_key_default ,"interKernelRefportKey")

DECLARE_CONSTANT_QSTRING(refport_default, "refportDefault")
const quint16 refport_default_default = 2020;


}

#endif // AOS_KERNEL_GLOBAL_COMMON_H
