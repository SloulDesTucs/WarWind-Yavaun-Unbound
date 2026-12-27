# Building War Wind: Yavaun Unbound

See [Readme.txt](Readme.txt) for gameplay, installation and launcher instructions. The release ZIP is for Windows and requires a separately installed copy of War Wind. Extract it before running the launcher.

## Compile from source

On Windows, install Git, Python with pefile (2024.8.26), the .NET Framework 4.x x86 compiler and the LLVM-MinGW toolchain pinned in [.github/workflows/build.yml](.github/workflows/build.yml). From a Git checkout run:

```powershell
./tools/build.ps1 -ToolchainBin C:/tools/llvm-mingw/bin
```

This regenerates shared vision, routing and native gameplay payloads, compiles the launcher, replay viewer, map generator and optional graphics module, then writes the archive and SHA-256 checksum under dist. The upstream cnc-ddraw renderer ships with its source references and patch files under Source/Optional-ModernGraphics/Renderer-Source-Reference.

## Game assets and licenses

The MIT license applies to original mod code. Third-party components retain the notices in Licenses. Game content remains subject to its rights holders' terms. The original game handles cinematics by default. To use the optional HD playback with media you already have permission to use, retain your existing Source/Videos directory beside the other mod files. VIDEO-MANIFEST.json lists the expected files.

## Code signing policy

Releases are unsigned. The tagged GitHub Actions build compiles the downloadable release from its recorded commit. The checksum allows players to check the downloaded ZIP. SloulDesTucs maintains the repository and publishes releases. For a future SignPath Foundation application, review signing requests against the tagged build and restrict approval to authorized project maintainers. Scope signing to the project's own compiled outputs. Confirm team MFA, review and approval assignments, privacy disclosures, and executable metadata before applying. See [SignPath Foundation conditions](https://signpath.org/terms).
