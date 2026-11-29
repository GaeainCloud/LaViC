TEMPLATE = subdirs
#CONFIG += ordered
win32 {
SUBDIRS += \
    sar_runtime \
    sarcore \
    test-sar \
    test-projection \

sar_runtime.depends = sarcore
test-sar.depends = sarcore
test-projection.depends = sarcore
}

unix {
SUBDIRS += \
    sar_runtime \
    sarcore

sar_runtime.depends = sarcore
}

