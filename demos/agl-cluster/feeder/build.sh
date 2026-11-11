#!/bin/sh
#
# Cross-build agl-cluster-feeder for an Automotive Grade Linux image (aarch64)
# with the image's Yocto SDK, on a Linux host or in WSL. This build has the
# KUKSA.val client (WITH_KUKSA) as well as the drive simulator.
#
#   sh build.sh <client-dir>
#
#   client-dir  the BluePrint AGL client package: include/,
#               lib/libaltia-blueprint-client.a (aarch64) and VERSION. It is
#               not public; contact Altia to obtain it. The client package the
#               VS Code extension writes into .altia/client/ is built for the
#               desktop, not for AGL. ALTIA_BLUEPRINT_CLIENT may name it instead
#               of the argument.
#
# Environment:
#   AGL_SDK_ENV          required: the SDK's environment script, for example
#                        <sdk>/environment-setup-aarch64-agl-linux
#   PROTOC, GRPC_CPP_PLUGIN  the host protoc and grpc_cpp_plugin, which must
#                        match the SDK's protobuf and gRPC versions. Unset,
#                        they are looked for under YOCTO_NATIVE, then on PATH
#   YOCTO_NATIVE         optional: a Yocto build tree's native sysroot
#                        components (<build>/tmp/sysroots-components/<host>),
#                        where protobuf-native and grpc-native put those tools
#                        and their shared libraries
#
# See README.md for where each comes from.
#
# The KUKSA .proto files come from the SDK sysroot (kuksa/val/v1), the same
# ones the image's databroker and the Flutter dashboard were built from.
#
# Output: build-agl/agl-cluster-feeder
#
set -e

HERE=$(cd "$(dirname "$0")" && pwd)
PKG=${1:-$ALTIA_BLUEPRINT_CLIENT}
if [ -z "$PKG" ]; then
    echo "build: name the BluePrint AGL client package: sh build.sh <client-dir>" >&2
    echo "build: it is not public; contact Altia to obtain it" >&2
    exit 1
fi
PKG=$(cd "$PKG" 2>/dev/null && pwd) || { echo "build: no directory $PKG" >&2; exit 1; }

if [ ! -f "$PKG/include/hmi/client.h" ] || [ ! -f "$PKG/lib/libaltia-blueprint-client.a" ]; then
    echo "build: no BluePrint client package (include/hmi/client.h, lib/libaltia-blueprint-client.a) at $PKG" >&2
    exit 1
fi

if [ -z "$AGL_SDK_ENV" ]; then
    echo "build: set AGL_SDK_ENV to the AGL SDK's environment script" >&2
    echo "build: (<sdk>/environment-setup-aarch64-agl-linux; see README.md)" >&2
    exit 1
fi
if [ ! -f "$AGL_SDK_ENV" ]; then
    echo "build: no SDK environment script at $AGL_SDK_ENV" >&2
    exit 1
fi
# shellcheck disable=SC1090
. "$AGL_SDK_ENV"

# Host tools: given, from a Yocto build tree (with their shared libraries),
# or on PATH
NATIVE_LIBS=
if [ -n "$YOCTO_NATIVE" ]; then
    [ -n "$PROTOC" ] || [ ! -x "$YOCTO_NATIVE/protobuf-native/usr/bin/protoc" ] || PROTOC=$YOCTO_NATIVE/protobuf-native/usr/bin/protoc
    [ -n "$GRPC_CPP_PLUGIN" ] || [ ! -x "$YOCTO_NATIVE/grpc-native/usr/bin/grpc_cpp_plugin" ] || GRPC_CPP_PLUGIN=$YOCTO_NATIVE/grpc-native/usr/bin/grpc_cpp_plugin
    NATIVE_LIBS=$(find "$YOCTO_NATIVE" -maxdepth 3 -type d -path "*/usr/lib" 2>/dev/null | tr '\n' ':')
fi
[ -n "$PROTOC" ] || PROTOC=$(command -v protoc || true)
[ -n "$GRPC_CPP_PLUGIN" ] || GRPC_CPP_PLUGIN=$(command -v grpc_cpp_plugin || true)
for tool in "$PROTOC" "$GRPC_CPP_PLUGIN"; do
    if [ -z "$tool" ] || [ ! -x "$tool" ]; then
        echo "build: protoc or grpc_cpp_plugin not found (set PROTOC and GRPC_CPP_PLUGIN, or YOCTO_NATIVE; see README.md)" >&2
        exit 1
    fi
done

INC=$SDKTARGETSYSROOT/usr/include
GEN=$HERE/build-agl/gen
OUT=$HERE/build-agl
mkdir -p "$GEN"

echo "build: generating the kuksa.val.v1 client from $INC/kuksa/val/v1"
LD_LIBRARY_PATH="$NATIVE_LIBS" "$PROTOC" -I"$INC" \
    --cpp_out="$GEN" \
    --grpc_out="$GEN" --plugin=protoc-gen-grpc="$GRPC_CPP_PLUGIN" \
    kuksa/val/v1/types.proto kuksa/val/v1/val.proto

OPT=-O2
if grep -q "configuration : Debug" "$PKG/VERSION"; then
    OPT=-O0
fi

echo "build: $CXX $OPT against $PKG"
# shellcheck disable=SC2086
$CXX $CXXFLAGS -std=c++17 -Wall -g $OPT -DWITH_KUKSA \
    -I"$HERE" -I"$GEN" -I"$PKG/include" \
    "$HERE/main.cpp" "$HERE/blueprint_link.cpp" "$HERE/vehicle_status.cpp" \
    "$HERE/vss_provider.cpp" "$HERE/drive_simulator.cpp" \
    "$HERE/kuksa_config.cpp" "$HERE/vss_client.cpp" \
    "$GEN/kuksa/val/v1/types.pb.cc" "$GEN/kuksa/val/v1/val.pb.cc" "$GEN/kuksa/val/v1/val.grpc.pb.cc" \
    $(pkg-config --cflags grpc++ protobuf) \
    $LDFLAGS -L"$PKG/lib" -laltia-blueprint-client \
    $(pkg-config --libs grpc++ protobuf) -lpthread \
    -o "$OUT/agl-cluster-feeder"

echo "build: $OUT/agl-cluster-feeder"
