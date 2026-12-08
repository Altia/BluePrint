# AGL Cluster

The instrument cluster of [Automotive Grade Linux](https://www.automotivelinux.org/)'s
Flutter demo ([`flutter-instrument-cluster`](https://git.automotivelinux.org/apps/flutter-instrument-cluster/),
which the AGL image runs as `flutter-cluster-dashboard`), rebuilt
as an Altia BluePrint design. It draws the same screen from the same
arithmetic: two dial gauges with animated needles, coolant and fuel arcs,
turn signals, warning lamps, the clock bar and the P R N D gear row.

The design is 1920 x 1080, the HDMI mode of the Raspberry Pi 5 the AGL image
runs on.  The display size can be set in the main.abp file (see Display construct).

> [!IMPORTANT]
> Requires BluePrint version 1.1 or newer.

## Running it

Open the folder in VS Code with the Altia BluePrint extension and play
`main.abp`, or from a command line:

```sh
blueprint --play main.abp
```

With nothing feeding it, the screen shows the Flutter app's initial values.

To see it drive, use the feeder (below). On Windows, after running **Setup
AI and Tools...** from the Altia BluePrint menu in VS Code (it writes the
BluePrint server and client API into `.altia/`), run this from the demo
folder:

```bat
run.bat
```

It builds the feeder, plays the design and feeds it a simulated drive cycle.
It needs the Visual Studio C++ tools (x64).

## Feeding it data

`main.abp` declares the two objects a host program writes through the
BluePrint client API, by path:

| Object | Type (module) | Fields |
|---|---|---|
| `vehicleStatus` | `VehicleStatus` (`vehicle-signals/vehicle_status_provider.abp`) | `speed`, `rpm`, `fuelLevel`, `coolantTemp`, `selectedGear` (`"P"` `"R"` `"N"` `"D"`), `performanceMode` (`"normal"` `"sport"` `"economy"`), the indicator and lamp booleans, `distanceUnit`, `temperatureUnit`, ... |
| `clock` | `Clock` (`provider.abp`) | `weekday`, `hour`, `minute` |

On the AGL image the Flutter app reads these signals from the KUKSA.val
databroker. The feeder in [feeder/](feeder/README.md) does the same: it
subscribes to the same Vehicle Signal Specification paths, handles them as
the Flutter app does, and writes the results here. On a desktop it plays a
simulated drive cycle instead.

The feeder's Windows build uses the client API the VS Code extension
provides. Its AGL build needs the BluePrint AGL client package, which is not
public: contact Altia to obtain it (see [feeder/README.md](feeder/README.md)).

## How it is built

| File | Flutter source (`lib/...`) | Contents |
|---|---|---|
| `main.abp` | `main.dart` | the Display, the Fonts, the Gradients, the screen metrics, the state objects and `Home` |
| `theme.abp` | (MaterialApp's default theme) | `TextTheme`: Liberation Sans line metrics and side bearings; `TextMargins`, the margins of the Layout item that places a Text as Flutter does |
| `provider.abp` | `provider.dart` | `Clock` |
| `vehicle-signals/vehicle_status_provider.abp` | `vehicle-signals/vehicle_status_provider.dart` | `VehicleStatus`, with Flutter's initial values |
| `screen/home.abp` | `screen/home.dart` | `Home`: the letterbox and the whole layout; `GearLetter` |
| `screen/widgets/*.abp` | `screen/widgets/*.dart` | `TurnSignal`, `LeftArc`, `RightArc`, `Signals`, `PerformanceMode` |
| `screen/widgets/gauges/*.abp` | `screen/widgets/gauges/*.dart` | `GaugeProps`, `CustomGauge`, and `AnimatedGauge` (the speed and RPM wrappers as one type) |
| `screen/paints/*.abp` | `screen/paints/*.dart` | `GaugeWedgePainter` / `GaugeSweepPainter` (painted with a `GaugePaints` of Gradients), `BarPainter` (the top and bottom bars as one type), `LeftPainter` / `RightPainter` |

Some techniques worth a look:

- **Self-contained types.** Every type takes what it reads as properties:
  the state, the text theme, the Fonts, the Gradients and the shared tint
  Material. No module depends on a name the design declares.
- **Canvas gradients as Gradients.** Flutter paints the dials and bars with
  `ui.Gradient` on a Canvas. Here each is a `Gradient` with Flutter's colours
  and stops, painted through a Shape's `fillGradient`
  (`screen/paints/gauge_paint.abp`, `screen/paints/bar_paint.abp`): the
  wedges and the swept fill are Arc wedges with radial gradients, the needle
  and ticks are Rects turned about the dial centre with linear gradients
  along them, and the bars are Polygons with a vertical one. Gradients are
  declared at the root only, so `main.abp` declares them, as it does the
  Fonts, and passes them to `Home`. The static wedges are drawn once into a
  buffer (`buffer: true`); only the sweep overlay redraws as the value moves.
- **Flutter's text placement.** `TextTheme` and `TextMargins` reproduce how
  Flutter positions a line of text: Material 3 line height, even leading, and
  each first glyph's side bearing.
- **Animation.** The gauge needles and arcs use Motions that restart from
  the current value on every update, as Flutter's `animateTo` does; the
  needles follow `Curves.linearToEaseOut`.

## Credits and licenses

This design is a port of AGL's Flutter instrument cluster,
[`apps/flutter-instrument-cluster`](https://git.automotivelinux.org/apps/flutter-instrument-cluster/)
at commit `6c20469` (2026-02-06), Copyright 2022 Aakash Solanki, licensed
under the Apache License, Version 2.0 ([LICENSE-APACHE](LICENSE-APACHE)).
The original has no NOTICE file.

The `.abp` files and the feeder's C++ sources are a rewrite of its Dart
sources in ABP and C++ by Altia, Inc., and so are a derivative work of it.
Altia's contributions are licensed under this repository's MIT License
([LICENSE-CODE.txt](../../LICENSE-CODE.txt)); the files as a whole remain
subject to the Apache License 2.0 terms of the original, and its copyright
notice above must be kept with them.

| Files | License |
|---|---|
| `*.abp`, `feeder/*.cpp`, `feeder/*.h`: ported from `flutter-instrument-cluster` | MIT for Altia's contributions ([LICENSE-CODE.txt](../../LICENSE-CODE.txt)); derived from Apache License 2.0 work ([LICENSE-APACHE](LICENSE-APACHE)), Copyright 2022 Aakash Solanki |
| `abp.project.yaml`, `run.bat`, the feeder's build and run scripts, the READMEs | MIT ([LICENSE-CODE.txt](../../LICENSE-CODE.txt)) |
| `images/*.png`: unchanged from `flutter-instrument-cluster` | Apache License 2.0 ([LICENSE-APACHE](LICENSE-APACHE)), Copyright 2022 Aakash Solanki |
| `fonts/*.ttf`: Liberation Sans 2.1.5 | SIL Open Font License 1.1 ([fonts/LICENSE](fonts/LICENSE)), Copyright 2012 Red Hat, Inc. |

The AGL logo (`images/logo_agl.png`) is a trademark of The Linux Foundation;
it appears here as it does in the original demo, to identify the platform the
cluster was built for.
