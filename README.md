# giDX2D

The giDX²2D Engine is a hobby project. It makes no claim to professionalism or completeness. No liability is assumed for possible damages resulting from the use of the software offered here.

## Build

Requires a C++17 compiler and the Windows SDK (tested with Visual Studio 2022). The old DirectX 7 SDK is not needed. Only 32-bit builds are possible, because Windows only ships Direct3D 7 as 32-bit.

```
cmake -A Win32 -B build
cmake --build build --config Release
```

A program links `gidx2d` and is created with `add_executable(name WIN32 ...)`.

## Example games

`Beispiele` contains three complete games: Snake, DetriZ and THB. The build above creates them, each in its own folder such as `build/Release/Snake`. They are skipped when giDX2D is part of another project.

## Documentation

Open `Hilfe/index.html` (German) or `Hilfe/en.html` (English) in a browser.

## License

Mozilla Public License 2.0, see `LICENSE`. This covers the engine only. The example games in `Beispiele`, including their graphics, sounds and level files, are not under the MPL: Copyright (c) Halit Ogul, all rights reserved.
