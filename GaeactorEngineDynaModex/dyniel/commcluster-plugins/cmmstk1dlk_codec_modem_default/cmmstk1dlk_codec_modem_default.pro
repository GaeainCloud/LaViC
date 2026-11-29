QT       += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = cmmstk1dlk_codec_modem_default
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS

include($$_PRO_FILE_PWD_/../../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-clapack.pri)

include($$_PRO_FILE_PWD_/../../../projects/sdk-exprtk.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-utils-heads.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-commcluster.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-commcluster-plugin-install.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-fastrtps.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-sqlite-orm.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeacomm.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-ecal_5.12.4.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-aff3ct.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-loggingservice.pri)

SOURCES += cmmstk1dlk_codec_modem_default.cpp
HEADERS += cmmstk1dlk_codec_modem_default.h

copyCommClusterPlugin(cmmstk1dlk_codec_modem_default)

DISTFILES += \
    cmmstk1dlk_codec_modem_default.json
