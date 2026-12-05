#!/bin/bash
cd /work
export PATH=/opt/msvc/bin/x86:$PATH
(mspdbsrv -start -shutdowntime -1 >/dev/null 2>&1 &) ; sleep 3
cmake -G Ninja -DCMAKE_CXX_FLAGS="/EHsc /Zc:strictStrings- /D_USE_MATH_DEFINES" -DCMAKE_SHARED_LINKER_FLAGS=/MAP -DCMAKE_MSVC_DEBUG_INFORMATION_FORMAT=Embedded -DCMAKE_POLICY_DEFAULT_CMP0141=NEW -B build-win -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=OFF \
 -DCMAKE_C_COMPILER=/opt/msvc/bin/x86/cl -DCMAKE_CXX_COMPILER=/opt/msvc/bin/x86/cl \
 -DCMAKE_LINKER=/opt/msvc/bin/x86/link -DCMAKE_RC_COMPILER=/opt/msvc/bin/x86/rc \
 -DCMAKE_MT=/opt/msvc/bin/x86/mt && cmake --build build-win -j$(nproc) -- -k 0
