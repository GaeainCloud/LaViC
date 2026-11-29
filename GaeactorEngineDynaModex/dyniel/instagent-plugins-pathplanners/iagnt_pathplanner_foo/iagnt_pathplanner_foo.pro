QT       += core

TARGET = iagnt_pathplanner_foo
TEMPLATE = lib
CONFIG += plugin c++17
CONFIG += force_debug_info

# https://doc.qt.io/qt-5/qfloat16.html
DEFINES += QT_NO_FLOAT16_OPERATORS


#include($$_PRO_FILE_PWD_/../../../projects/sdk-pybind11.pri)

include($$_PRO_FILE_PWD_/../../../projects/sdk-spline.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-gaeactor-utils-heads.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../../projects/sdk-iagnt-pathplanners-plugin-install.pri)

SOURCES += iagnt_pathplanner_foo.cpp
HEADERS += iagnt_pathplanner_foo.h

copyIagntPathPlannerPlugin(iagnt_pathplanner_foo)

DISTFILES += \
    iagnt_pathplanner_foo.json
