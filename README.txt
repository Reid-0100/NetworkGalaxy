NetworkGalaxy 1.0
=================
An interactive 3D view of network activity on your Windows PC.

NetworkGalaxy groups local TCP connections, TCP listeners and UDP endpoints
by process ID (PID). Each planet represents a process. Hover over the sun
to see system-wide totals, then explore individual planets to find out
which processes account for those entries.


RUN THE APP
-----------

If you have a Release build, keep NetworkGalaxy.exe and its assets folder
together. Extract the entire package before launching the app.

    NetworkGalaxy.exe
    assets\fonts\
    assets\shaders\

Double-click NetworkGalaxy.exe. You can also open PowerShell in the folder
containing the executable and run:

    .\NetworkGalaxy.exe

You do not need VS Code or a compiler to run a built copy. The app was
tested on Windows 11 x64 with OpenGL 3.3 and GLSL 3.30. Use a graphics
driver that supports these features.


EXPLORE THE GALAXY
------------------

    Hover over the sun       See the Local Host overview and TCP states.
    Hover over a planet      See its process name, PID and network counts.
    Hold right mouse + drag  Rotate the camera around the galaxy.
    Scroll the mouse wheel   Zoom in or out.
    Close the window         Exit the application.

Try hovering over a large planet. Compare its TCP and UDP counts with the
totals on the sun. Move the cursor into empty space to resume orbital motion.

How to read the display

- Larger planets represent more network entries. Size uses a logarithmic
  scale to keep smaller processes visible.
- Two planets can have the same program name when the program runs multiple
  processes. Check the PID to distinguish them.
- Colors, textures and rings are decorative. Similar planets do not imply
  that two processes are related or communicating with each other.
- TCP and UDP group entries by protocol. IPv4 and IPv6 group the same
  entries by address family. Each pair adds up to the total. For example,
  one IPv6 TCP connection counts once toward TCP and once toward IPv6.

The app reads Windows network tables in the background and compares
successive snapshots. It tracks added, removed and changed entries across
IPv4 and IPv6. TCP states are grouped into Listening, Connecting,
Established, Closing and Other. UDP endpoints have no TCP state.

Entry counts do not measure bandwidth. A listening socket can appear even
when it is idle. NetworkGalaxy does not inspect packet contents.


BUILD FROM SOURCE
-----------------

Recommended Windows development environment

- Visual Studio 2022 or Build Tools 2022 with Desktop development with C++,
  the MSVC x64 compiler, C++20 support and a Windows SDK
- CMake with the Visual Studio 17 2022 generator
- raylib 6.0 source code, including its CMakeLists.txt
- PowerShell for the commands below

1. Download or clone the project. Open PowerShell in the project root,
   where CMakeLists.txt, src, include and assets are located.

2. Check how CMake locates raylib before configuring the project:

       Select-String -Path .\CMakeLists.txt -Pattern 'raylib'

   If the file references a local raylib source directory, update that
   path to your own extracted raylib 6.0 folder. For example, use
   C:/Libraries/raylib-6.0 if that folder contains raylib's CMakeLists.txt.

3. Configure and build. Run each command after the previous one succeeds.

       cmake -S . -B build -G "Visual Studio 17 2022" -A x64
       cmake --build build --config Release

4. Launch the Release build from the project root.

       .\build\Release\NetworkGalaxy.exe

   To change the target frame rate, planet scale or visual effects, edit
   include\GalaxySettings.h and rebuild. These are compile-time settings.


RUN THE MONITORING TESTS
------------------------

From the project root in PowerShell, run:

    .\build\Release\NetworkGalaxy.exe --test
    $LASTEXITCODE

The five checks cover process grouping, protocol statistics, snapshot data
integrity, static snapshot comparison and live monitoring consistency.
A successful run prints "All tests passed." and returns exit code 0.
These checks cover the monitoring logic. Inspect the graphics separately.

Counts vary as processes open and close sockets. "Unique keys" can be lower
than "Raw entries" because multiple entries can share a key. The snapshot
should preserve the raw entry count and the TCP and UDP subtotals.


TROUBLESHOOTING
---------------

Planets appear flat, textures are missing or shader changes do not appear
    Close the app. Check that assets\shaders and assets\fonts are beside
    the executable. To refresh the assets after a Release build, run this
    command from the project root, then relaunch the app:

    Copy-Item .\assets .\build\Release\ -Recurse -Force

    If the issue persists, launch from PowerShell and check the startup log
    for the shader filename and any compilation errors.

A process appears as Unknown
    Windows may restrict access to the process, or it may have exited
    between samples. The PID can still help identify the entry.

The app closes when the editor closes
    Launch NetworkGalaxy.exe directly from File Explorer so that its
    lifetime is independent of the editor's terminal session.
