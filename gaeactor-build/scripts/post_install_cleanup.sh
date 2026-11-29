#!/bin/bash
set -euo pipefail

if [[ $# -ne 1 ]]; then
    echo "Usage: $0 <deploy_path>" >&2
    exit 1
fi

deploy_path="$1"

if [[ -d "${deploy_path}/lnx/bin" ]]; then
    chmod +x "${deploy_path}/lnx/bin"/* || true
    chmod +x "${deploy_path}/lnx/bin/gaeactor-hub-manager" || true
    chmod +x "${deploy_path}/lnx/bin/gaeactor-hub" || true
    chmod +x "${deploy_path}/lnx/bin/MPAR-Service" || true
    chmod +x "${deploy_path}/lnx/bin/sar_runtime" || true
    chmod +x "${deploy_path}/lnx/bin/gaeactor-process-monitor" || true
    chmod +x "${deploy_path}/lnx/bin/SensorClusterService" || true
    chmod +x "${deploy_path}/lnx/bin/CommPhysicsLayerService" || true
fi

rm -f "${deploy_path}/lnx/lib/libaosk_"*.so*
rm -f "${deploy_path}/lnx/lib/libcgntvemsigf_"*.so*
rm -f "${deploy_path}/lnx/lib/libcgntviff_"*.so*
rm -f "${deploy_path}/lnx/lib/libcgntvkg_"*.so*
rm -f "${deploy_path}/lnx/lib/libcgntvswsigf_"*.so*
rm -f "${deploy_path}/lnx/lib/libcmmstk1dlk_"*.so*
rm -f "${deploy_path}/lnx/lib/libcmmstk2nwk_"*.so*
rm -f "${deploy_path}/lnx/lib/libcmmstk3tsf_"*.so*
rm -f "${deploy_path}/lnx/lib/libcmmstk4app_"*.so*
rm -f "${deploy_path}/lnx/lib/libfreqdist_"*.so*
rm -f "${deploy_path}/lnx/lib/libfreqhopping_"*.so*
rm -f "${deploy_path}/lnx/lib/libpropagator_"*.so*
rm -f "${deploy_path}/lnx/lib/librcs_"*.so*
rm -f "${deploy_path}/lnx/lib/libgaingraph_"*.so*
rm -f "${deploy_path}/lnx/lib/libheightevent_"*.so*
rm -f "${deploy_path}/lnx/lib/libiagnt_"*.so*
rm -f "${deploy_path}/lnx/lib/libsensorcluster_"*.so*
rm -f "${deploy_path}/lnx/lib/libsensorfusionunit_"*.so*
