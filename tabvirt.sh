#!/bin/bash
#export LD_LIBRARY_PATH=/home/matheus/Projetos/libs/Qt/5.11.1/gcc_64/lib
export LD_LIBRARY_PATH=/home/matheus/Documentos/Projetos/libs/Qt/5.15.0/gcc_64/lib:/home/matheus/Documentos/Projetos/libs/boost_1_67_0/stage/lib/:/home/matheus/Documentos/Projetos/libs/tbb/build/linux_intel64_gcc_cc9.3.0_libc2.31_kernel5.4.0_release/
#export QT_DEBUG_PLUGINS=1

if [ "$1" == "debug" ]; then
#ddd -tui ./tabvirt
lldb ./bazel-bin/tabvirt -- $@
elif [ "$1" == "perf" ]; then
perf stat -d ./tabvirt -- $@
else
QT_MESSAGE_PATTERN="[%{type}] %{message}\n%{backtrace depth=25}" QT_WAYLAND_DISABLE_WINDOWDECORATION=1 __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia ./bazel-bin/tabvirt --stderrthreshold=0 $@
fi
