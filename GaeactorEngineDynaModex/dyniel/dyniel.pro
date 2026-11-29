TEMPLATE = subdirs
#CONFIG += ordered






win32 {

SUBDIRS += \
    CommPhysicsLayerService \
    CommPhysicsLayerGraphService \
    DoctrineClusterService \
    cognitivecluster \
    cognitivecluster-plugins \
    freqdist \
    freqdist-plugins \
    gaeaobject \
    gaingraph \
    gaingraph-plugins \
    heightevent \
    heightevent-plugins \
    instagent \
    instagent-plugins-dynamics \
    instagent-plugins-pathplanners \
    instagent-plugins-rschedulers \
    instagent-plugins-vardecorators \
    demservice-standalone \
    dynielmssn \
    dynielx \
    dyniely \
    dynielraw \
    Filters \
    gaeacomm \
    gaeactor-hub-manager \
    gaeactor-hub-managerd \
    sensorcluster \
    sensorcluster-plugins \
    propagator \
    propagator-plugins \
    radionoise \
    commcluster \
    commcluster-plugins \
    VehicleTestbench \
    test-common \
    dynielcore \
    dyniel \
    test-instagent1 \
    test-instagent2 \
    gaeactor-hub \
    test-instagent3 \
    test-instagent-linear \
    test-agentdata-validator \
    test-gaeacomm \
    test-gaingraph \
    test-heightevent \
    test-freqdist \
    test-instagent-purepursuit \
    test-pybind11 \
    test-pathplanners \
    SensorClusterService \
    CommClusterService \
    CognitiveClusterService \
    GaeaVariable \
    test-propagator \
    test-filters \
    RCS \
    RCS-plugins \
    test-rcs \
    gaeactor-process-viewer\
    gaeactor-process-monitor\
    gaeactor-system-monitor \
    test-BehaviorTree

propagator.depends = GaeaVariable commcluster demservice-standalone GaeaVariable
propagator-plugins.depends = instagent commcluster demservice-standalone propagator
commcluster.depends = demservice-standalone gaeacomm GaeaVariable
commcluster-plugins.depends = demservice-standalone commcluster instagent
cognitivecluster.depends = demservice-standalone gaeacomm GaeaVariable
cognitivecluster-plugins.depends = demservice-standalone cognitivecluster instagent
sensorcluster.depends = demservice-standalone gaeacomm instagent GaeaVariable propagator
sensorcluster-plugins.depends = demservice-standalone sensorcluster gaeacomm propagator
gaeacomm.depends = demservice-standalone
dynielmssn.depends = dynielcore
dyniel.depends = dynielcore
dynielx.depends = dynielcore dynielmssn
dyniely.depends = dynielcore dynielmssn gaeacomm
dynielraw.depends = dynielcore dynielmssn
instagent.depends = gaeacomm gaeaobject GaeaVariable commcluster freqdist gaingraph propagator
test-gaeacomm.depends = instagent
test-common.depends = instagent
test-agentdata-validator.depends = instagent
gaeactor-hub.depends = instagent sensorcluster CommClusterService CognitiveClusterService SensorClusterService CommPhysicsLayerService DoctrineClusterService
test-instagent1.depends = instagent
test-instagent2.depends = instagent
test-instagent3.depends = instagent
test-instagent-linear.depends = instagent
test-instagent-purepursuit.depends = instagent
instagent-plugins-dynamics.depends = instagent
instagent-plugins-rschedulers.depends = instagent
instagent-plugins-vardecorators.depends = instagent
instagent-plugins-pathplanners.depends = instagent
test-pathplanners.depends = instagent
test-filters.depdends = Filters

SensorClusterService.depends = gaeacomm instagent sensorcluster
CommClusterService.depends = gaeacomm instagent commcluster
CognitiveClusterService.depends = gaeacomm instagent commcluster cognitivecluster
DoctrineClusterService.depends = gaeacomm instagent commcluster cognitivecluster
CommPhysicsLayerService.depends = gaeacomm instagent commcluster propagator freqdist radionoise gaingraph
CommPhysicsLayerGraphService.depends = gaeacomm instagent commcluster

gaingraph.depends =  gaeacomm gaeaobject propagator
gaingraph-plugins.depends = gaingraph instagent gaeacomm
freqdist.depends = gaeacomm
freqdist-plugins.depends = freqdist instagent gaeacomm
heightevent.depends = instagent gaeacomm
heightevent-plugins.depends = heightevent instagent gaeacomm

radionoise.depends = instagent gaeacomm GaeaVariable

gaeactor-hub-manager.depends = gaeacomm instagent sensorcluster commcluster
gaeactor-hub-managerd.depends = gaeacomm instagent sensorcluster commcluster

VehicleTestbench.depends = instagent
test-pybind11.depends = instagent
test-gaingraph.depends = gaeacomm gaeaobject instagent gaingraph
test-heightevent.depends = heightevent
test-freqdist.depends = gaeacomm gaeaobject instagent
test-propagator.depends = gaeacomm gaeaobject instagent

test-filters.depends = Filters
Filters.depends = gaeacomm
test-common.depends = gaeacomm sensorcluster

RCS.depends = GaeaVariable
test-rcs.depends = RCS RCS-plugins

gaeactor-process-viewer.depends = gaeacomm
gaeactor-process-monitor.depends = gaeacomm instagent
gaeactor-system-monitor.depends = gaeacomm

}

unix {

SUBDIRS += \
    CommPhysicsLayerService \
    CommPhysicsLayerGraphService \
    DoctrineClusterService \
    cognitivecluster \
    cognitivecluster-plugins \
    freqdist \
    freqdist-plugins \
    gaeaobject \
    gaingraph \
    gaingraph-plugins \
    heightevent \
    heightevent-plugins \
    instagent \
    instagent-plugins-dynamics \
    instagent-plugins-pathplanners \
    instagent-plugins-rschedulers \
    instagent-plugins-vardecorators \
    demservice-standalone \
    dynielmssn \
    dynielx \
    dyniely \
    dynielraw \
    Filters \
    gaeacomm \
    gaeactor-hub-manager \
    gaeactor-hub-managerd \
    sensorcluster \
    sensorcluster-plugins \
    propagator \
    propagator-plugins \
    radionoise \
    commcluster \
    commcluster-plugins \
    dynielcore \
    dyniel \
    gaeactor-hub \
    SensorClusterService \
    CommClusterService \
    CognitiveClusterService \
    GaeaVariable \
    RCS \
    RCS-plugins \
    test-rcs \
    test-screen-projection \
    gaeactor-process-viewer \
    gaeactor-process-viewer-console \
    gaeactor-process-monitor \
#    gaeactor-system-monitor


propagator.depends = GaeaVariable commcluster demservice-standalone GaeaVariable
propagator-plugins.depends = instagent commcluster demservice-standalone propagator
commcluster.depends = demservice-standalone gaeacomm GaeaVariable
commcluster-plugins.depends = demservice-standalone commcluster instagent gaeacomm
cognitivecluster.depends = demservice-standalone gaeacomm GaeaVariable instagent
cognitivecluster-plugins.depends = demservice-standalone cognitivecluster instagent
sensorcluster.depends = demservice-standalone gaeacomm instagent GaeaVariable propagator freqdist gaingraph
sensorcluster-plugins.depends = demservice-standalone sensorcluster instagent gaeacomm propagator
gaeacomm.depends = demservice-standalone
dynielmssn.depends = dynielcore
dyniel.depends = dynielcore
dynielx.depends = dynielcore dynielmssn heightevent
dyniely.depends = dynielcore dynielmssn gaeacomm
dynielraw.depends = dynielcore dynielmssn
instagent.depends = gaeacomm gaeaobject GaeaVariable commcluster freqdist gaingraph propagator
gaeactor-hub.depends = instagent sensorcluster CommClusterService CognitiveClusterService SensorClusterService CommPhysicsLayerService DoctrineClusterService
instagent-plugins-dynamics.depends = instagent
instagent-plugins-rschedulers.depends = instagent
instagent-plugins-vardecorators.depends = instagent
instagent-plugins-pathplanners.depends = instagent
test-pathplanners.depends = instagent

gaingraph.depends =  gaeacomm gaeaobject propagator
gaingraph-plugins.depends = gaingraph instagent gaeacomm
freqdist.depends = gaeacomm
freqdist-plugins.depends = freqdist instagent gaeacomm
heightevent.depends = instagent gaeacomm
heightevent-plugins.depends = heightevent instagent gaeacomm

radionoise.depends = instagent gaeacomm

SensorClusterService.depends = gaeacomm instagent sensorcluster
CommClusterService.depends = gaeacomm instagent commcluster
CognitiveClusterService.depends = gaeacomm instagent commcluster cognitivecluster
DoctrineClusterService.depends = gaeacomm instagent commcluster cognitivecluster
CommPhysicsLayerService.depends = gaeacomm instagent commcluster propagator freqdist radionoise gaingraph
CommPhysicsLayerGraphService.depends = gaeacomm instagent commcluster

gaeactor-hub-manager.depends = gaeacomm instagent sensorcluster commcluster
gaeactor-hub-managerd.depends = gaeacomm instagent sensorcluster commcluster

test-filters.depends = Filters
Filters.depends = gaeacomm
test-common.depends = gaeacomm sensorcluster

RCS.depends = GaeaVariable
RCS-plugins.depends = RCS
test-rcs.depends = RCS RCS-plugins
test-screen-projection.depends = instagent

gaeactor-process-viewer.depends = gaeacomm
gaeactor-process-viewer-console.depends = gaeacomm
gaeactor-process-monitor.depends = gaeacomm instagent
#gaeactor-system-monitor.depends = gaeacomm
}

SUBDIRS += \
    gaeactor-environment-service \
    test-demservice-standalone




