# NetworkGalaxy

**NetworkGalaxy** is a Windows desktop application that turns live
network activity into an interactive 3D galaxy. Running processes are
represented as planets, while their network activity is collected and
visualized in real time.

> **Project status:** Version 1.0\
> **Platform:** Windows 10/11 (64-bit)\
> **Language:** C++\
> **Rendering:** raylib 6.0, OpenGL, GLSL

------------------------------------------------------------------------

## 1. Features

-   **Live network monitoring**
    -   Collects TCP and UDP network information.
    -   Supports IPv4 and IPv6.
    -   Uses the Windows IP Helper API to retrieve network-table
        information.
-   **Process-based visualization**
    -   Groups network entries by process ID (PID).
    -   Displays processes as planets in a 3D galaxy.
    -   Visual appearance and planet size are driven by process network
        activity.
-   **Connection statistics**
    -   Reports TCP states such as Listening, Connecting, Established,
        and Closing.
    -   Shows protocol and address-family statistics.
-   **Snapshot comparison**
    -   Compares network snapshots to identify added and removed
        entries.
    -   Provides live monitoring consistency checks.
-   **3D rendering**
    -   Interactive 3D scene powered by raylib and OpenGL.
    -   Custom GLSL shaders for planet lighting, the central object, and
        the background.
    -   Bloom post-processing and a procedural space background.
-   **Command-line diagnostics**
    -   Includes a `--test` mode for monitoring and data-integrity
        checks.

## 2. Download

### Option A --- Download the source code

1.  Open the [NetworkGalaxy GitHub
    repository](https://github.com/Reid-0100/NetworkGalaxy).

2.  Select **Code → Download ZIP**.

3.  Extract the ZIP archive to a folder, for example:

    `F:\jobProjects\NetworkGalaxy`

Alternatively, clone the repository using Git:

``` powershell
git clone https://github.com/Reid-0100/NetworkGalaxy.git
cd NetworkGalaxy
```

### Option B --- Download a prebuilt application

If a packaged Windows build is published, download it from the
repository's **Releases** page:

[NetworkGalaxy
Releases](https://github.com/Reid-0100/NetworkGalaxy/releases)

If no release is available, build the application from source by
following the instructions below. The source-code repository does not
itself guarantee that a ready-to-run `.exe` is attached.

## 3. Requirements

### To run a prebuilt version

-   Windows 10 or Windows 11, 64-bit.
-   A graphics driver that supports OpenGL 3.3 or later.
-   A GPU capable of hardware-accelerated 3D rendering.

### To build from source

Install the following tools:

  -----------------------------------------------------------------------
  Component               Requirement             Purpose
  ----------------------- ----------------------- -----------------------
  Operating system        Windows 10/11 64-bit    Target platform

  Visual Studio           Visual Studio 2022 or   MSVC C++ compiler
                          VS 2022 Build Tools     

  C++ workload            Desktop development     Compiler, Windows SDK
                          with C++                and build tools

  CMake                   CMake 3.20+ recommended Project configuration
                                                  and build generation

  raylib                  raylib 6.0              Windowing, input and
                                                  rendering framework

  Git                     Recent version          Clone and update the
                                                  source
  -----------------------------------------------------------------------

The project uses the Windows IP Helper API for network-table collection.
This API is included with the Windows SDK.

### Graphics requirements

NetworkGalaxy uses OpenGL shaders. Make sure your graphics driver
supports OpenGL 3.3 or later. An integrated GPU may work, but
performance depends on the GPU and the scene settings.

## 4. Build from source

### Step 1 --- Install Visual Studio C++ tools

In the Visual Studio Installer, install **Desktop development with
C++**. Ensure that the MSVC toolset and a Windows 10 or Windows 11 SDK
are selected.

### Step 2 --- Install CMake and raylib

Install CMake and obtain **raylib 6.0**.

If you build raylib separately, note its installation directory. For
example, the development machine used for this project stored raylib at:

`F:\Libraries\raylib-6.0`

This is an example path only. Use the path on your own computer.

### Step 3 --- Check the project files

Extract or clone the repository. The project should include the C++
source, headers, shader assets, and its CMake build configuration.

Keep the `assets` directory with the application. The renderer loads
shader and font assets at runtime; moving the executable without its
required assets may prevent the application from starting correctly.

### Step 4 --- Configure the project

Open **x64 Native Tools Command Prompt for VS 2022** or a PowerShell
session where the Visual Studio C++ build tools are available.

Change to the project directory:

``` powershell
cd F:\jobProjects\NetworkGalaxy
```

Configure with CMake:

``` powershell
cmake -S . -B build
```

If CMake cannot locate raylib, provide the raylib installation or
package configuration path used on your machine. For example, if raylib
provides a CMake package configuration:

``` powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="F:\Libraries\raylib-6.0"
```

The exact path and configuration option depend on how raylib was
installed and how the project's `CMakeLists.txt` locates it. If
configuration fails, inspect the CMake error and verify the raylib
include and library paths before building.

### Step 5 --- Build the Release version

``` powershell
cmake --build build --config Release
```

For a Debug build:

``` powershell
cmake --build build --config Debug
```

The executable is normally generated under the corresponding
configuration directory, for example:

``` text
build\Release\NetworkGalaxy.exe
build\Debug\NetworkGalaxy.exe
```

If your CMake generator uses a different output directory, use the path
printed by the build output.

## 5. Run the application

Run the Release build from the project root:

``` powershell
.\build\Release\NetworkGalaxy.exe
```

Or run the Debug build:

``` powershell
.\build\Debug\NetworkGalaxy.exe
```

**Important:** Run the application with the repository's required assets
available. The expected runtime asset structure includes:

``` text
NetworkGalaxy/
├── assets/
│   ├── fonts/
│   └── shaders/
├── include/
├── src/
├── CMakeLists.txt
└── README.md
```

The exact contents may change as the project evolves. Do not delete or
rename shader and font files referenced by the source code.

## 6. Command-line test mode

NetworkGalaxy provides a diagnostic mode that collects network
information and runs consistency checks without opening the 3D
visualization.

From the project root, run:

``` powershell
.\build\Release\NetworkGalaxy.exe --test
```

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

The process exit code can be checked in PowerShell:

``` powershell
$LASTEXITCODE
```

An exit code of `0` indicates that the test process completed
successfully.

## 7. Understanding the visualization

-   **Planet:** Represents a process identified by its PID.
-   **Planet size and appearance:** Used to visually distinguish process
    activity.
-   **Network data:** Collected from Windows network tables and grouped
    by process.
-   **Background and lighting:** Generated using the project's GLSL
    shaders and rendering pipeline.

The visualization is intended to make network activity easier to
explore. It is not a packet analyzer and does not display packet
payloads, browsing history, or the contents of encrypted traffic.

## 8. Permissions and limitations

-   Some processes may appear as `Unknown` if Windows denies access to
    their process information or if the process exits while data is
    being collected.
-   Network entries can change rapidly. Counts may differ between
    consecutive snapshots.
-   UDP does not have TCP connection states; TCP state fields therefore
    do not apply to UDP entries.
-   The application displays information available through the Windows
    network APIs. It does not guarantee that every network activity
    source or every process can be identified.
-   Rendering performance and GPU usage depend on display resolution,
    graphics hardware, driver version, and the active rendering effects.
-   NetworkGalaxy is currently a Windows-focused project. Other
    operating systems are not supported by this version.

## 9. Troubleshooting

### CMake cannot find raylib

Verify that raylib 6.0 is installed and that the path supplied to CMake
points to the correct package or installation directory. Check the
project's CMake configuration for the expected raylib discovery method.

### The application opens but shaders or fonts fail to load

Keep the `assets` directory in the expected location relative to the
working directory. Launch the executable from the project root when
testing:

``` powershell
cd F:\jobProjects\NetworkGalaxy
.\build\Release\NetworkGalaxy.exe
```

### Some process names are shown as Unknown

This can happen when Windows restricts access to process information.
Try running the application with appropriate permissions if you need to
inspect protected processes. Do not assume that an unknown process is
malicious.

### The application does not start or rendering looks incorrect

Update your GPU driver and verify OpenGL 3.3 support. Run the
application from PowerShell so that startup and shader-loading messages
remain visible.

## 10. Technologies

-   **C++**
-   **Windows IP Helper API**
-   **raylib 6.0**
-   **OpenGL 3.3**
-   **GLSL shaders**
-   **CMake**
-   **Visual Studio 2022 / MSVC**

## 11. License

No license is specified in this README. Check the repository for a
`LICENSE` file before reusing, modifying, or redistributing the code.

------------------------------------------------------------------------

**Repository:** <https://github.com/Reid-0100/NetworkGalaxy>
