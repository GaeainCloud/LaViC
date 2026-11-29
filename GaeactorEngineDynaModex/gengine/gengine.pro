TEMPLATE = subdirs
#CONFIG += ordered

SUBDIRS += \
    genginecore \
    genginetest \
    genginetool \
    phos-core \
    phos-plugins \

genginecore.depends = phos-core
genginetool.depends = phos-core genginecore
phos-plugins.depends = phos-core
genginetest.depends = phos-core genginecore
