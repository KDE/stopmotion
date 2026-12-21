# SPDX-FileCopyrightText: 2021-2026 Linuxstopmotion contributors; see the AUTHORS file for details
# SPDX-License-Identifier: GPL-2.0-or-later

###
# general project setup
###
cmake_minimum_required(VERSION 3.31)

if(POLICY CMP0205)
  cmake_policy(SET CMP0205 NEW)
endif()

project(stopmotion
  VERSION 0.10.0
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# use KDE's build settings from extra-cmake-modules
find_package(ECM 6.13 REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

include(KDEInstallDirs6)
include(KDECMakeSettings)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
include(KDECompilerSettings NO_POLICY_SCOPE)
kde_enable_exceptions()

###
# find external dependencies
###

# Qt
find_package(Qt6 6.8
  COMPONENTS Widgets Multimedia Xml LinguistTools
  REQUIRED)

# KArchive, to read and write project files
find_package(KF6Archive 6.13
  REQUIRED)

# KWidgetsAddons, for message boxes
find_package(KF6WidgetsAddons 6.13
  REQUIRED)

# libVorbisFile
find_package(PkgConfig REQUIRED)
pkg_check_modules(VorbisFile REQUIRED IMPORTED_TARGET vorbisfile)

# libgphoto2, for DSLRs and system cameras
include(FeatureSummary)
pkg_check_modules(LibGPhoto2 IMPORTED_TARGET libgphoto2>=2.5)
add_feature_info(LibGPhoto2 LibGPhoto2_FOUND "Capture from DSLRs and system cameras")

if(BUILD_TESTING)
  find_package(Qt6 6.8 REQUIRED
    COMPONENTS Test
  )
endif ()

feature_summary(WHAT PACKAGES_FOUND PACKAGES_NOT_FOUND ENABLED_FEATURES DISABLED_FEATURES)

include(ECMDeprecationSettings)
ecm_set_disabled_deprecation_versions(
  QT 6.8.0
  KF 6.13.0
  )
add_compile_definitions(QT_ENABLE_STRICT_MODE_UP_TO=0x060800)

add_compile_definitions(STOPMOTION_VERSION="${PROJECT_VERSION}")

# where translations and the manual are installed and looked up at runtime;
# packagers can override the latter with TRANSLATIONS_PATH, LOCALE_PATH and
# HTML_PATH
set(STOPMOTION_TRANSLATIONS_INSTALL_DIR ${KDE_INSTALL_DATADIR}/stopmotion/translations)
set(STOPMOTION_DOC_INSTALL_DIR ${KDE_INSTALL_DATAROOTDIR}/doc/stopmotion)
if(NOT TRANSLATIONS_PATH)
  set(TRANSLATIONS_PATH ${CMAKE_INSTALL_PREFIX}/${STOPMOTION_TRANSLATIONS_INSTALL_DIR})
endif()
if(NOT LOCALE_PATH)
  set(LOCALE_PATH ${CMAKE_INSTALL_PREFIX}/${KDE_INSTALL_LOCALEDIR})
endif()
if(NOT HTML_PATH)
  set(HTML_PATH ${CMAKE_INSTALL_PREFIX}/${STOPMOTION_DOC_INSTALL_DIR}/manual)
endif()
add_compile_definitions(TRANSLATIONS_PATH="${TRANSLATIONS_PATH}")
add_compile_definitions(LOCALE_PATH="${LOCALE_PATH}")
add_compile_definitions(HTML_PATH="${HTML_PATH}")
# to find the manual when running from the build directory
if(NOT PROJECT_SOURCE_DIR STREQUAL PROJECT_BINARY_DIR)
  file(CREATE_LINK ${PROJECT_SOURCE_DIR}/manual ${PROJECT_BINARY_DIR}/manual
    COPY_ON_ERROR SYMBOLIC)
endif()

include(ECMQtDeclareLoggingCategory)
ecm_qt_declare_logging_category(STOPMOTION_DEBUG_SOURCES
  HEADER stopmotion_debug.h
  IDENTIFIER STOPMOTION_LOG
  CATEGORY_NAME org.kde.stopmotion
  DESCRIPTION "Stopmotion"
  EXPORT STOPMOTION
  )

add_subdirectory(src)

###
# handle translation files
###
file(GLOB TS_FILES CONFIGURE_DEPENDS "translations/stopmotion_*.ts")
qt_add_lrelease(TS_FILES ${TS_FILES} QM_FILES_OUTPUT_VARIABLE QM_FILES)
# KDE's translations, synced into poqm/
include(ECMPoQmTools)
ecm_install_po_files_as_qm(poqm)

###
# create executable and link libraries
###
add_executable(stopmotion
  src/main.cpp
  src/config.cpp
  src/domain/domainfacade.cpp
  src/domain/observernotifier.cpp
  src/foundation/uiexception.cpp
  src/foundation/stringwriter.cpp
  src/domain/animation/animation.cpp
  src/domain/animation/animationimpl.cpp
  src/domain/animation/frame.cpp
  src/domain/animation/sound.cpp
  src/domain/animation/scenevector.cpp
  src/domain/animation/errorhandler.cpp
  src/presentation/imagecache.cpp
  src/presentation/frontends/nonguifrontend/nonguifrontend.cpp
  src/presentation/frontends/qtfrontend/mainwindowgui.cpp
  src/presentation/frontends/qtfrontend/qtfrontend.cpp
  src/application/runanimationhandler.cpp
  src/domain/undo/commandadd.cpp
  src/domain/undo/commandmove.cpp
  src/domain/undo/commandremove.cpp
  src/domain/undo/commandsetimage.cpp
  src/domain/undo/commandaddsound.cpp
  src/domain/undo/commandrenamesound.cpp
  src/domain/undo/commandremovesound.cpp
  src/domain/undo/commandaddscene.cpp
  src/domain/undo/commandmovescene.cpp
  src/domain/undo/commandremovescene.cpp
  src/domain/undo/filelogger.cpp
  src/domain/animation/workspacefile.cpp
  src/application/camerahandler.cpp
  src/presentation/frontends/qtfrontend/frameview.cpp
  src/presentation/frontends/qtfrontend/flexiblespinbox.cpp
  src/presentation/frontends/qtfrontend/menuframe.cpp
  src/presentation/frontends/qtfrontend/flexiblelineedit.cpp
  src/application/soundhandler.cpp
  src/presentation/frontends/qtfrontend/framepreferencesmenu.cpp
  src/application/editmenuhandler.cpp
  src/domain/animation/scene.cpp
  src/technical/projectserializer.cpp
  src/technical/audio/oggvorbis.cpp
  src/technical/audio/audioformat.cpp
  src/technical/audio/qtaudiodriver.cpp
  src/technical/grabber/imagegrabber.cpp
  src/technical/grabber/commandlinegrabber.cpp
  src/technical/grabber/cameragrabber.cpp
  src/technical/grabber/qtcameragrabber.cpp
  src/presentation/frontends/qtfrontend/imagegrabthread.cpp
  src/presentation/frontends/qtfrontend/preferencesmenu.cpp
  src/foundation/preferencestool.cpp
  src/application/modelhandler.cpp
  src/presentation/frontends/qtfrontend/toolsmenu.cpp
  src/application/languagehandler.cpp
  src/technical/video/videofactory.cpp
  src/technical/video/videoencoder.cpp
  src/presentation/frontends/qtfrontend/importtab.cpp
  src/presentation/frontends/qtfrontend/framebar/framebar.cpp
  src/presentation/frontends/qtfrontend/framebar/framethumbview.cpp
  src/presentation/frontends/qtfrontend/framebar/filenamesfromurlsiterator.cpp
  src/presentation/frontends/qtfrontend/framebar/scenearrowbutton.cpp
  src/presentation/frontends/qtfrontend/framebar/scenethumbview.cpp
  src/presentation/frontends/qtfrontend/framebar/thumbview.cpp
  src/presentation/frontends/qtfrontend/framebar/thumbdragger.cpp
  src/presentation/frontends/qtfrontend/exporttab.cpp
  src/presentation/frontends/qtfrontend/videofiledialog.cpp
  src/presentation/frontends/qtfrontend/helpwindow.cpp
  src/presentation/frontends/qtfrontend/editobserver.cpp
  src/technical/util.cpp
  src/technical/stringiterator.cpp
  src/application/externalcommand.cpp
  src/application/externalcommandwithtemporarydirectory.cpp
  src/presentation/frontends/qtfrontend/aboutdialog.cpp
  src/presentation/frontends/qtfrontend/devicetab.cpp
  src/presentation/frontends/frontend.cpp
  src/domain/undo/command.cpp
  src/domain/undo/undoredoobserver.cpp
  src/domain/undo/commandlogger.cpp
  src/domain/undo/executor.cpp
  src/domain/undo/addallcommands.cpp
  src/domain/undo/random.cpp
  ${STOPMOTION_DEBUG_SOURCES}
  )

# link to Qt libraries
target_link_libraries(stopmotion
  PRIVATE
  Qt6::Core
  Qt6::Widgets
  Qt6::Multimedia
  Qt6::Xml
  )
# link to libVorbis, KArchive, KWidgetsAddons
target_link_libraries(stopmotion
  PRIVATE
  PkgConfig::VorbisFile
  KF6::Archive
  KF6::WidgetsAddons
  )

if(LibGPhoto2_FOUND)
  target_sources(stopmotion PRIVATE src/technical/grabber/gphotograbber.cpp)
  target_compile_definitions(stopmotion PRIVATE HAVE_GPHOTO2)
  target_link_libraries(stopmotion PRIVATE PkgConfig::LibGPhoto2)
endif()

target_include_directories(stopmotion
  PRIVATE
  .
  src
  src/domain
  src/domain/animation
  src/foundation
  src/presentation
  src/presentation/frontends/nonguifrontend
  src/presentation/frontends/qtfrontend
  )

###
# handle installation
###
install(TARGETS stopmotion ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(FILES org.kde.stopmotion.desktop
  DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES org.kde.stopmotion.metainfo.xml
  DESTINATION ${KDE_INSTALL_METAINFODIR})
install(FILES graphics/stopmotion.png
  DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/32x32/apps)
install(FILES graphics/stopmotion.svg
  DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/apps)
ecm_qt_install_logging_categories(
  EXPORT STOPMOTION
  FILE stopmotion.categories
  DESTINATION ${KDE_INSTALL_LOGGINGCATEGORIESDIR}
  )
install(FILES ${QM_FILES}
  DESTINATION ${STOPMOTION_TRANSLATIONS_INSTALL_DIR})
install(FILES stopmotion.1
  DESTINATION ${KDE_INSTALL_MANDIR}/man1)
install(DIRECTORY manual
  DESTINATION ${STOPMOTION_DOC_INSTALL_DIR})
