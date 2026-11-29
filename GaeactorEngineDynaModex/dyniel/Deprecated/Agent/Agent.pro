QT -= gui

TEMPLATE = lib
DEFINES += AGENT_LIBRARY

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0


include($$_PRO_FILE_PWD_/../../projects/sdk-armadillo.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-instagent.pri)
include($$_PRO_FILE_PWD_/../../projects/sdk-spline.pri)

SOURCES += \
    Agent.cpp \
    AgentContext.cpp \
    AgentDyniel/AgentDyniel.cpp \
    AgentInstagent/AgentInstagent.cpp

HEADERS += \
    AgentContext.h \
    AgentDyniel/AgentDyniel.h \
    AgentGlobals.h \
    AgentInstagent/AgentInstagent.h \
    Agent_global.h \
    Agent.h

# Default rules for deployment.
unix {
    target.path = /usr/lib
}
!isEmpty(target.path): INSTALLS += target
