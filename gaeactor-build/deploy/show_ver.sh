#!/bin/bash
CRTDIR=$(pwd)
VERSION_DIR=$CRTDIR/VERSION
cur_major_ver=$(grep "VER_MAJOR" "$VERSION_DIR" | cut -d'=' -f2)
cur_minor_ver=$(grep "VER_MINOR" "$VERSION_DIR" | cut -d'=' -f2)
cur_revision_ver=$(grep "VER_REVISION" "$VERSION_DIR" | cut -d'=' -f2)
cur_build_ver=$(grep "VER_BUILD" "$VERSION_DIR" | cut -d'=' -f2)
cur_build_date=$(grep "BUILD_DATE" "$VERSION_DIR" | cut -d'=' -f2)
cur_build_gaeactor_commit_sha=$(grep "GAEACTOR_COMMIT_SHA" "$VERSION_DIR" | cut -d'=' -f2)
cur_build_dynamodex_commit_sha=$(grep "DYNAMODEX_COMMIT_SHA" "$VERSION_DIR" | cut -d'=' -f2)
cur_build_mpar_commit_sha=$(grep "MPAR_COMMIT_SHA" "$VERSION_DIR" | cut -d'=' -f2)
cur_build_sar_commit_sha=$(grep "SAR_COMMIT_SHA" "$VERSION_DIR" | cut -d'=' -f2)
cur_build_deconflictor_commit_sha=$(grep "Deconflictor_COMMIT_SHA" "$VERSION_DIR" | cut -d'=' -f2)
cur_build_cppsharedartifacts_commit_sha=$(grep "CppSharedArtifacts_COMMIT_SHA" "$VERSION_DIR" | cut -d'=' -f2)

echo "Version: release_${cur_major_ver}.${cur_minor_ver}.${cur_revision_ver}.${cur_build_ver}"
echo "Build date: ${cur_build_date}"
echo "gaeactor_commit_sha: ${cur_build_gaeactor_commit_sha}"
echo "dynamodex_commit_sha: ${cur_build_dynamodex_commit_sha}"
echo "mpar_commit_sha: ${cur_build_mpar_commit_sha}"
echo "sar_commit_sha: ${cur_build_sar_commit_sha}"
echo "Deconflictor_commit_sha: ${cur_build_deconflictor_commit_sha}"
echo "CppSharedArtifacts_commit_sha: ${cur_build_cppsharedartifacts_commit_sha}"
