# agl-cluster-feeder

A C++ program that drives the agl-cluster design through the Altia BluePrint
client API. It writes the vehicle state into the design's `vehicleStatus` and
`clock` objects, from one of two sources:

- **`--source kuksa`** (AGL only): subscribes to the KUKSA.val databroker
  exactly as the Flutter dashboard does, with the same configuration, token
  and TLS settings, and handles each signal as the dashboard's
  `vss_provider.dart` does. One difference: when `use-tls` is set but the CA
  certificate cannot be read, the dashboard connects without TLS; the feeder
  refuses to connect, so the token is never sent in clear text.
- **`--source sim`**: plays a simulated 43-second drive cycle at 20 Hz
  (idle, pull away, a left lane change, motorway, a right exit, a stop with
  hazards), so the design moves on a desktop with no vehicle data.

## Building and running on Windows

The Windows build has the drive simulator only. You need:

- the Visual Studio C++ tools (x64);
- the BluePrint server and client API in the demo's `.altia/` folder: open the
  demo folder in VS Code with the Altia BluePrint extension and run
  **Setup AI and Tools...** from the Altia BluePrint menu.

Then, from the demo folder:

```bat
run.bat
```

`run.bat` builds the feeder (`feeder\build.bat`, against `.altia\client`),
plays `main.abp` with the API port open, and starts the feeder. Ctrl+C, or
closing the blueprint window, ends both. To build only:

```bat
feeder\build.bat [client-dir]
```

To feed a design that is already running, for example one open in VS Code
with **Open API Port...**, start the feeder yourself:

```bat
feeder\build\agl-cluster-feeder.exe --port 7569 --source sim
```

After updating the extension, run **Setup AI and Tools...** again and rebuild:
a client and server on different protocol versions refuse to connect.

## Building for Automotive Grade Linux

The AGL build adds the KUKSA.val client. It is cross-compiled for the
image's processor (aarch64) with the image's Yocto SDK, and links the
BluePrint client API built for AGL.

**The BluePrint AGL client package is not public. Contact Altia to obtain
it.** The client API that the VS Code extension writes into `.altia/client/`
is built for the desktop and cannot be used for AGL. Running the design on
the AGL device likewise needs the BluePrint server for AGL, which Altia
provides.

The build runs on a Linux x86_64 host or in WSL, and needs three things:

| What | Setting | Where it comes from |
|---|---|---|
| The BluePrint AGL client package | `build.sh` argument, or `ALTIA_BLUEPRINT_CLIENT` | Altia (see above) |
| The AGL SDK for the image | `AGL_SDK_ENV`: the SDK's environment script, `<sdk>/environment-setup-aarch64-agl-linux` | Built from the image's Yocto build with `bitbake <image> -c populate_sdk`, which writes an installer to `<build>/tmp/deploy/sdk/`; installing it creates `<sdk>`. The SDK's target sysroot supplies gRPC, protobuf and the `kuksa/val/v1` `.proto` files |
| A host `protoc` and `grpc_cpp_plugin` | `PROTOC` and `GRPC_CPP_PLUGIN`, or `YOCTO_NATIVE`, or `PATH` | They must be the same protobuf and gRPC versions as the SDK's. The surest source is the Yocto build that made the image: give `YOCTO_NATIVE=<build>/tmp/sysroots-components/x86_64` and the script uses its `protobuf-native` and `grpc-native` tools and their libraries (build them with `bitbake protobuf-native grpc-native` if they are missing). Otherwise set `PROTOC` and `GRPC_CPP_PLUGIN`, or put matching tools on `PATH` |

```sh
export AGL_SDK_ENV=<sdk>/environment-setup-aarch64-agl-linux
export YOCTO_NATIVE=<build>/tmp/sysroots-components/x86_64    # or PROTOC / GRPC_CPP_PLUGIN
sh feeder/build.sh <client-dir>
```

`build.sh` generates the `kuksa.val.v1` client from the SDK's `.proto` files,
then compiles. The output is `feeder/build-agl/agl-cluster-feeder`.

On the device, start the feeder beside the BluePrint server playing the
design:

```sh
agl-cluster-feeder --port 7569          # --source kuksa is the AGL default
```

It reads the databroker settings from the dashboard's own files, as the
Flutter app does: `/etc/xdg/AGL/kuksa.toml`, then
`/etc/xdg/AGL/flutter-cluster-dashboard/kuksa.toml`, each overridden by the
same file under `$XDG_CONFIG_HOME` when it is set.

## Options

```
agl-cluster-feeder [--host HOST] [--port PORT] [--source kuksa|sim] [--verbose]
                   [--exit-with-blueprint]
```

| Option | Meaning |
|---|---|
| `--host`, `--port` | blueprint's API endpoint. Default `ALTIA_BLUEPRINT_HOST` / `ALTIA_BLUEPRINT_PORT`, else `127.0.0.1:7569` |
| `--source` | `kuksa` (the default where built with KUKSA) or `sim` |
| `--verbose` | Print every signal update as it arrives |
| `--exit-with-blueprint` | Exit when blueprint goes away after a connection was made, instead of reconnecting (`run.bat` uses it) |

The feeder keeps the state itself: it connects, or reconnects, whenever
blueprint is available, and writes the whole state again after each
connection. When the design changes a field by itself (a restart, a reload),
the feeder writes it back.

## Files

| File | Flutter source (`lib/vehicle-signals/...`) | Contents |
|---|---|---|
| `main.cpp` | | Options, the main loop, the 5 s clock |
| `vss_path.h` | `vss_path.dart` | The Vehicle Signal Specification paths |
| `vss_client.*` | `vss_client.dart` | The `VAL.Subscribe` stream (kuksa.val.v1), with reconnection |
| `vss_provider.*` | `vss_provider.dart` | Each signal into the state: gear numbers to letters, the beam interlock, the steering-wheel toggles, units |
| `kuksa_config.*` | `../config.dart` | The databroker address, TLS and token |
| `vehicle_status.*` | `vehicle_status_provider.dart`, `../provider.dart` | The state the feeder mirrors into the design |
| `blueprint_link.*` | (Riverpod's `ref.watch`) | Writes the state into `vehicleStatus.*` and `clock.*` over the client API |
| `drive_simulator.*` | | The simulated drive cycle (`--source sim`) |
| `build.bat`, `build.sh` | | The Windows and AGL builds |
| `run-play.ps1` | | The run part of `run.bat` |

Threads: a source thread (the KUKSA subscription or the simulator) fills a
queue; the main thread drains it and makes every client API call.
