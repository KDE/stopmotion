KDE Stopmotion
==============

Stopmotion is a program to create stop motion animations.
See <https://invent.kde.org/multimedia/stopmotion> for more information.

Formerly it was known under the name of _Linux Stopmotion_, there is
still documentation at <http://linuxstopmotion.org>.


INSTALLATION
------------

You need the following packages installed to compile:
- C++ compiler with C++20 support (GCC or Clang)
- CMake >= 3.31
- pkg-config
- Extra CMake Modules >= 6.13
- Qt >= 6.8 with the modules Core, Gui, Widgets, Multimedia, Xml and
  Linguist tools (and Test for the unit tests)
- KDE Frameworks >= 6.13: KArchive and KWidgetsAddons
- vorbisfile
- optionally libgphoto2 >= 2.5, to use DSLRs and system cameras

For example, in Debian 13 or newer, or a similarly recent Ubuntu, you
would open a terminal and type:

    sudo apt install build-essential cmake pkgconf extra-cmake-modules qt6-base-dev qt6-multimedia-dev qt6-tools-dev qt6-l10n-tools libkf6archive-dev libkf6widgetsaddons-dev libvorbis-dev libgphoto2-dev

In openSUSE you type:

    sudo zypper install cmake gcc-c++ pkgconf kf6-extra-cmake-modules qt6-base-devel qt6-multimedia-devel qt6-linguist-devel kf6-karchive-devel kf6-kwidgetsaddons-devel libvorbis-devel libgphoto2-devel

Once the dependencies are installed you can navigate to the source
code directory and type the following to build Stopmotion:

    mkdir build-cmake
    cd build-cmake
    cmake ..
    cmake --build .

If you want to install, make sure the user has sufficient rights (or switch to su)

    cmake --install .


CAMERAS
-------

Stopmotion grabs pictures in one of three ways, which you choose in
Settings → Configure Stopmotion → Video Import:

- Qt Multimedia, the default, works with webcams and other video
  devices. It needs the FFmpeg plugin of Qt Multimedia, which is part of
  the package `libqt6multimedia6` in Debian.
- gPhoto2 shows the live view of DSLRs and system cameras on USB and
  captures photos at full resolution. It is available if Stopmotion was
  built with libgphoto2.
- External programs such as `vgrabbj`, `uvccapture` or `dvgrab` grab
  the pictures, as in earlier versions of Stopmotion.

Exporting to video runs an external program as well, by default `ffmpeg`,
which creates H.264 or MPEG-4 videos.


WHO CAN USE IT
--------------
Everyone can use this application as it is distributed under the
GPL licence (See the file `COPYING` for more details).


DO YOU WANT TO CONTRIBUTE?
--------------------------
Do not hesitate to contact us if you want to contribute with translations,
graphics, code, +++

The mailing list is at `stopmotion@kde.org`

Your help is very much appreciated.

DEVELOPMENT
-----------

After `cmake`, the following targets are available, for example with
`cmake --build build --target <target>`:

- `all`: build the project, the resulting executable is called `stopmotion`
- `test-stopmotion`: build the unit tests
- `test`: run the unit tests, as does `ctest`
- `clean`: remove all build products
- `install`: install stopmotion

You can tell CMake to install in a specific location:

    cmake -DCMAKE_INSTALL_PREFIX=<specific/location> <path/to/source/dir>

You can also specify the paths to the translations and the HTML documentation
by setting `-DTRANSLATIONS_PATH=`, `-DLOCALE_PATH=` and `-DHTML_PATH=`.

Please see `src/domain/undo/README.md` for some notes on Stopmotion's
architecture.
