# NetworkGalaxy

**NetworkGalaxy** is a Windows desktop application that turns live
network activity into an interactive 3D galaxy. It collects
network-table information, groups entries by process, and visualizes
processes as planets.

> **Version:** 1.0\
> **Platform:** Windows 10/11 (64-bit)\
> **Language:** C++\
> **Graphics:** raylib 6.0, OpenGL, GLSL

------------------------------------------------------------------------

## Contents

-   [Features](#features)
-   [Download](#download)
-   [Requirements](#requirements)
-   [Build from source](#build-from-source)
-   [Run the application](#run-the-application)
-   [Command-line diagnostics](#command-line-diagnostics)
-   [Understanding the visualization](#understanding-the-visualization)
-   [Permissions and limitations](#permissions-and-limitations)
-   [Troubleshooting](#troubleshooting)
-   [Technology stack](#technology-stack)

## Features

-   **Live network monitoring**
    -   Collects TCP and UDP network-table information.
    -   Supports IPv4 and IPv6.
    -   Uses the Windows IP Helper API.
-   **Process-based visualization**
    -   Groups network entries by process ID (PID).
    -   Represents processes as planets in a 3D scene.
    -   Uses visual properties to distinguish processes and their
        network activity.
-   **Connection statistics**
    -   Reports TCP states such as Listening, Connecting, Established,
        and Closing.
    -   Displays protocol and address-family statistics.
-   **Snapshot comparison**
    -   Compares network snapshots to identify added and removed
        entries.
    -   Includes live monitoring consistency checks.
-   **3D rendering**
    -   Interactive 3D visualization powered by raylib and OpenGL.
    -   Custom GLSL shaders for planet lighting, the central object, and
        the background.
    -   Procedural space background and optional post-processing
        shaders.
-   **Command-line diagnostics**
    -   Provides a `--test` mode for monitoring and data-integrity
        checks.

## Download

### Download the source code

1.  Open the [NetworkGalaxy GitHub
    repository](https://github.com/Reid-0100/NetworkGalaxy).
2.  Select **Code → Download ZIP**.
3.  Extract the archive to any folder where you have permission to store
    and run applications.

Alternatively, clone the repository with Git:

``` powershell
git clone https://github.com/Reid-0100/NetworkGalaxy.git
cd NetworkGalaxy
```

### Download a prebuilt application

If a Windows build is published, check the repository's [Releases
page](https://github.com/Reid-0100/NetworkGalaxy/releases).

If no packaged release is available, build the application from source
using the instructions below. Downloading the source-code ZIP does not
necessarily provide a ready-to-run executable.

## Requirements

### To run a prebuilt version

-   Windows 10 or Windows 11, 64-bit.
-   A graphics driver supporting OpenGL 3.3 or later.
-   A GPU capable of hardware-accelerated 3D rendering.
-   The application's required runtime assets (including shaders and
    fonts).

### To build from source

Install the following development tools:

  -----------------------------------------------------------------------
  Component               Requirement             Purpose
  ----------------------- ----------------------- -----------------------
  Operating system        Windows 10/11, 64-bit   Target platform

  Visual Studio           Visual Studio 2022 or   MSVC C++ compiler
                          VS 2022 Build Tools     

  C++ workload            Desktop development     Compiler and Windows
                          with C++                SDK

  CMake                   CMake 3.20 or later     Project configuration
                          recommended             and build

  raylib                  raylib 6.0              Windowing, input, and
                                                  rendering

  Git                     Recent version          Clone and update the
                                                  source
  -----------------------------------------------------------------------

The Windows IP Helper API is provided by the Windows SDK.

## Build from source

### 1. Install the C++ build tools

Install Visual Studio 2022 or Visual Studio 2022 Build Tools. In the
Visual Studio Installer, select the **Desktop development with C++**
workload and ensure that an MSVC toolset and a Windows 10 or Windows 11
SDK are installed.

### 2. Install CMake and raylib

Install CMake and obtain **raylib 6.0**.

Use an installation location appropriate for your computer. The commands
below do not assume a particular drive or folder.

### 3. Open a developer terminal

Open **x64 Native Tools Command Prompt for VS 2022** or a PowerShell
terminal in which the Visual Studio C++ build tools are available.

Change directory to the folder where you cloned or extracted the
project. For example:

``` powershell
cd "<path-to-your-NetworkGalaxy-folder>"
```

Replace the placeholder with the actual location of the project on your
computer.

### 4. Configure the project with CMake

Run:

``` powershell
cmake -S . -B build
```

If CMake cannot locate raylib, provide the raylib package or
installation path using the discovery method supported by your raylib
installation and the project's CMake configuration. For example, where a
CMake package configuration is available:

``` powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="<path-to-your-raylib-installation>"
```

Replace the placeholder with the actual raylib location. The required
option may differ depending on how raylib was installed and how the
project's `CMakeLists.txt` finds the dependency.

### 5. Build the Release version

``` powershell
cmake --build build --config Release
```

To build a Debug version instead:

``` powershell
cmake --build build --config Debug
```

With a Visual Studio multi-configuration generator, the executable is
typically created under:

``` text
build/
└── Release/
    └── NetworkGalaxy.exe
```

The exact output location may vary with the CMake generator and project
configuration. Check the build output if the executable is not at this
location.

## Run the application

Run the Release executable from the project directory:

``` powershell
.\build\Release\NetworkGalaxy.exe
```

If your build generated the executable in a different location, use that
path instead.

**Keep the runtime assets with the application.** NetworkGalaxy loads
shader and font files at runtime. Do not remove, rename, or separate the
required files under the `assets` directory. When launching the program,
use a working directory from which the application's asset paths can be
resolved.

The source repository includes an `assets` directory containing the
rendering resources used by the application.

## Command-line diagnostics

NetworkGalaxy includes a diagnostic mode that collects network
information and runs consistency checks without opening the 3D
visualization.

From the project directory, run:

``` powershell
.\build\Release\NetworkGalaxy.exe --test
```

If your executable is in another location, adjust the command
accordingly.

The diagnostic output includes:

-   Process-level network statistics.
-   TCP and UDP entry counts.
-   IPv4 and IPv6 entry counts.
-   TCP state statistics.
-   Snapshot data-integrity checks.
-   Static snapshot comparison checks.
-   Live monitoring samples and added/removed entry counts.

A successful test run ends with:

``` text
All tests passed.
```

In PowerShell, check the program's exit code with:

``` powershell
$LASTEXITCODE
```

An exit code of `0` indicates that the test process completed
successfully.

## Understanding the visualization

-   **Planet:** Represents a process identified by its PID.
-   **Planet size and appearance:** Help distinguish processes and
    represent aspects of their network activity.
-   **Network statistics:** Are collected from Windows network tables
    and grouped by process.
-   **Background and lighting:** Are rendered using the project's GLSL
    shaders.

NetworkGalaxy is intended to make network activity easier to explore. It
is not a packet analyzer and does not display packet payloads, browsing
history, or the contents of encrypted traffic.

## Permissions and limitations

-   Some processes may appear as `Unknown` if Windows denies access to
    their process information or if a process exits while data is being
    collected.
-   Network entries can change rapidly, so counts may differ between
    consecutive snapshots.
-   UDP does not use TCP connection states; TCP state fields do not
    apply to UDP entries.
-   The application displays information exposed through the Windows
    network APIs. It cannot guarantee that every network activity source
    or process can be identified.
-   Rendering performance and GPU usage depend on display resolution,
    graphics hardware, driver version, and active rendering effects.
-   This version is designed for Windows. Other operating systems are
    not currently supported.

## Troubleshooting

### CMake cannot find raylib

Confirm that raylib 6.0 is installed. Check the project's CMake
configuration to determine how it locates raylib, then provide the
correct package or installation path if necessary.

### Shaders or fonts fail to load

Keep the `assets` directory in the expected location and launch the
application with a working directory that allows its asset paths to
resolve. If running from a terminal, first change to the project
directory, then launch the executable.

### Some process names are shown as Unknown

Windows may restrict access to information about certain processes. This
does not by itself mean that a process is malicious. If appropriate, try
running the application with elevated permissions.

### The application does not start or rendering looks incorrect

Update your graphics driver and verify that the GPU supports OpenGL 3.3
or later. Launch the application from PowerShell so that startup and
shader-loading messages remain visible.

## Technology stack

-   C++
-   Windows IP Helper API
-   raylib 6.0
-   OpenGL 3.3
-   GLSL shaders
-   CMake
-   Visual Studio 2022 / MSVC

## License

Check the repository for a `LICENSE` file before reusing, modifying, or
redistributing this project. If no license file is present, the
repository has not explicitly granted reuse permissions.

------------------------------------------------------------------------

**Repository:** <https://github.com/Reid-0100/NetworkGalaxy>
