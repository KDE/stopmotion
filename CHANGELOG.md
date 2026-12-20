0.10.0 (2026-12-19)
===================

Changes
* Use ECM for project settings similar to other KDE applications.
* Use KArchive instead of libarchive to read and write project files.
* Use Qt XML instead of libxml2 for project files and preferences.
* Require Qt 6.8 and KDE Frameworks 6.13 (KArchive, KWidgetsAddons);
  libgphoto2 is optional.
* Export videos with ffmpeg as H.264, the default, or MPEG-4. The
  entries for avconv, which is not developed any more, and mencoder are
  removed. Existing preferences get the new entries, those that use
  avconv switch to H.264, and the former ffmpeg entry exports at a high
  constant quality instead of an impossibly low bit rate.
* Exported videos contain the sounds of the frames. Export commands can
  use them as $AUDIOFILE.
* Show messages and questions like other KDE applications.
* Rename the desktop file to org.kde.stopmotion.desktop and install
  AppStream metadata.

Features
* Grab camera pictures with Qt Multimedia and libgphoto2. Qt Multimedia
  works with webcams without an external program, libgphoto2 shows the
  live view of DSLRs and system cameras and takes photos at full
  resolution.
* Offer the translations from KDE's translation teams.

Bugfixes
* Sounds were not played at all since the port to Qt 6.
* Fix various bugs found by AI that nobody yet reported, among them:
  * Sounds played garbled or too fast, mono files and other sample rates
    at the wrong speed.
  * A failing camera command or crash recovery ended Stopmotion.
  * A failure to open or save a project ended Stopmotion or lost the
    current project.
  * Dropped files were added more than once.
  * A second instance of Stopmotion could delete the frames of the first.
  * Deleting a frame while its sound played, or playing back after
    frames were deleted, could crash.
  * The preferences tabs could edit the wrong row or become empty.
  * Failing export commands were not reported, and every video export
    left a temporary directory behind.
  * Copying files failed on file systems without links, such as FAT.
* Fix the tests with GCC 15 and sanitizers (Debian #1097941).
* Fix multiple memory leaks.


0.9.0 (2025-05-25)
==================

Changes
* Port to Qt 6 (!25, thanks to Florian Satzger and Mark Penner)


0.8.7 (2024-06-09)
==================

Changes
* The project is now officially called to KDE Stopmotion.
* Support for qmake has been removed. Use CMake instead.

Features
* Port serialization to libarchive. libtar is abandoned. (thanks to
  Bastian Germann)

Bugfixes
* The .sto files miss the tar trailer. (#16, thanks to Bastian Germann
  for providing a fix)

Improvements
* Use pkg-config to find dependencies vorbisfile and xml2 (thanks to
  Barak Pearlmutter)
* Remove code that relies on deprecation in Qt 5, this is a
  preparation to move to Qt 6.


0.8.6 (2023-01-8)
=================

Changes
* New build system using CMake. The qmake one is deprecated and will be removed.

Features
* The test executable can be executed as a CMake test target
  (make test-stopmotion && make test).

Bugfixes

Improvements
* Fixed various warnings from Clang, GCC, and Qt 5.15.
