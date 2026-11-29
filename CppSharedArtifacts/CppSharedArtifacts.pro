TEMPLATE = subdirs

win32 {

SUBDIRS = gaeactor-utils \
        crashservice \
        loggingservice \
        gaeactor-utils-location \
        gaeactor-presentation\
        gaeactor-presentation-test8 \
        gaeactor-presentation-test9 \
        triangle

loggingservice.depends = crashservice
gaeactor-utils.depends = loggingservice
gaeactor-presentation.depends = triangle
gaeactor-utils-location.depends = crashservice loggingservice gaeactor-utils
gaeactor-presentation-test8.depends = gaeactor-presentation
gaeactor-presentation-test9.depends = gaeactor-presentation
}

unix {

SUBDIRS = gaeactor-utils \
        crashservice \
        loggingservice \
        gaeactor-utils-location \

loggingservice.depends = crashservice
gaeactor-utils.depends = loggingservice
gaeactor-utils-location.depends = crashservice loggingservice gaeactor-utils
}
