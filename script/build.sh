#!/bin/bash
rm -Rf build
mkdir build
cd build
cmake -DmetadataSdkDir=../../vms_plugin_dev/metadata_sdk -DCMAKE_BUILD_TYPE=Release ../../vms_plugin_dev
cmake --build . --config Release