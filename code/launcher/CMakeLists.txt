cmake_minimum_required(VERSION 3.16)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
project(quakezero_launcher C)

set(CODE ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(ROOT ${CODE}/..)

set(LAUNCHER_VERSION "" CACHE STRING "Version to report instead of PRODUCT_VERSION")
set(LAUNCHER_ICNS "" CACHE FILEPATH "macOS bundle icon")

file(STRINGS ${ROOT}/version.txt PRODUCT_VERSION LIMIT_COUNT 1)
if(LAUNCHER_VERSION)
  set(PRODUCT_VERSION ${LAUNCHER_VERSION})
endif()

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
foreach(name SDL_TEST_LIBRARY SDL_TESTS SDL_EXAMPLES SDL_INSTALL SDL_AUDIO SDL_GPU SDL_CAMERA SDL_JOYSTICK SDL_HAPTIC SDL_HIDAPI
             SDL_POWER SDL_SENSOR SDL_VULKAN SDL_OPENGLES SDL_RENDER_GPU SDL_RENDER_VULKAN SDL_RENDER_D3D SDL_RENDER_D3D12)
  set(${name} OFF CACHE BOOL "" FORCE)
endforeach()
foreach(name SDL_VIDEO SDL_RENDER SDL_DIALOG SDL_TRAY)
  set(${name} ON CACHE BOOL "" FORCE)
endforeach()
if(WIN32)
  set(SDL_OPENGL OFF CACHE BOOL "" FORCE)
  set(SDL_RENDER_D3D11 ON CACHE BOOL "" FORCE)
endif()
add_subdirectory(${CODE}/SDL3 ${CMAKE_BINARY_DIR}/SDL3 EXCLUDE_FROM_ALL)

set(SOURCES
  launcher.c
  launcher_jpeg.c
  launcher_logo.c
  launcher_fonts.c
  launcher_flags.c
  launcher_steam.c
  launcher_stbtt.c
  launcher_security.c)
if(EXISTS ${CODE}/libs/monocypher/monocypher.c)
  list(APPEND SOURCES ${CODE}/libs/monocypher/monocypher.c ${CODE}/libs/monocypher/monocypher-ed25519.c)
endif()
foreach(name inflate inffast inftrees adler32 crc32 zutil)
  list(APPEND SOURCES ${CODE}/zlib/${name}.c)
endforeach()
foreach(name jaricom jcapimin jcarith jchuff jcicc jcinit jclhuff jcmarker jcmaster jcomapi jcparam jcphuff jctrans
             jdapimin jdarith jdatadst jdatasrc jdhuff jdicc jdinput jdlhuff jdmarker jdmaster jdphuff jdtrans jerror
             jfdctflt jmemmgr jmemnobs jpeg_nbits)
  list(APPEND SOURCES ${CODE}/libjpeg-turbo/src/${name}.c)
endforeach()
foreach(name jcapistd-12 jcapistd-16 jcapistd-8 jccoefct-12 jccoefct-8 jccolor-12 jccolor-16 jccolor-8 jcdctmgr-12
             jcdctmgr-8 jcdiffct-12 jcdiffct-16 jcdiffct-8 jclossls-12 jclossls-16 jclossls-8 jcmainct-12 jcmainct-16
             jcmainct-8 jcprepct-12 jcprepct-16 jcprepct-8 jcsample-12 jcsample-16 jcsample-8 jdapistd-12 jdapistd-16
             jdapistd-8 jdcoefct-12 jdcoefct-8 jdcolor-12 jdcolor-16 jdcolor-8 jddctmgr-12 jddctmgr-8 jddiffct-12
             jddiffct-16 jddiffct-8 jdlossls-12 jdlossls-16 jdlossls-8 jdmainct-12 jdmainct-16 jdmainct-8 jdmerge-12
             jdmerge-8 jdpostct-12 jdpostct-16 jdpostct-8 jdsample-12 jdsample-16 jdsample-8 jfdctfst-12 jfdctfst-8
             jfdctint-12 jfdctint-8 jidctflt-12 jidctflt-8 jidctfst-12 jidctfst-8 jidctint-12 jidctint-8 jidctred-12
             jidctred-8 jquant1-12 jquant1-8 jquant2-12 jquant2-8 jutils-12 jutils-16 jutils-8)
  list(APPEND SOURCES ${CODE}/libjpeg-turbo/src/wrapper/${name}.c)
endforeach()

set(ART_SOURCE ${ROOT}/content/launcher/launcher.jpg)
set(ART_HEADER ${CMAKE_CURRENT_BINARY_DIR}/launcher_art.h)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${ART_SOURCE})
file(SIZE ${ART_SOURCE} ART_SIZE)
file(WRITE ${ART_HEADER}.tmp "static const unsigned char launcherArt[] = {\n")
set(ART_AT 0)
while(ART_AT LESS ART_SIZE)
  file(READ ${ART_SOURCE} ART_HEX OFFSET ${ART_AT} LIMIT 2048 HEX)
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," ART_HEX "${ART_HEX}")
  file(APPEND ${ART_HEADER}.tmp "${ART_HEX}\n")
  math(EXPR ART_AT "${ART_AT} + 2048")
endwhile()
file(APPEND ${ART_HEADER}.tmp "};\n")
configure_file(${ART_HEADER}.tmp ${ART_HEADER} COPYONLY)

set(COMMANDS_SOURCE ${ROOT}/content/launcher/commands.bin)
set(COMMANDS_HEADER ${CMAKE_CURRENT_BINARY_DIR}/launcher_commands.h)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${COMMANDS_SOURCE})
file(SIZE ${COMMANDS_SOURCE} COMMANDS_SIZE)
file(WRITE ${COMMANDS_HEADER}.tmp "static const unsigned char launcherCommands[] = {\n")
set(COMMANDS_AT 0)
while(COMMANDS_AT LESS COMMANDS_SIZE)
  file(READ ${COMMANDS_SOURCE} COMMANDS_HEX OFFSET ${COMMANDS_AT} LIMIT 2048 HEX)
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," COMMANDS_HEX "${COMMANDS_HEX}")
  file(APPEND ${COMMANDS_HEADER}.tmp "${COMMANDS_HEX}\n")
  math(EXPR COMMANDS_AT "${COMMANDS_AT} + 2048")
endwhile()
file(APPEND ${COMMANDS_HEADER}.tmp "};\n")
configure_file(${COMMANDS_HEADER}.tmp ${COMMANDS_HEADER} COPYONLY)

set(SEASON_HEADER ${CMAKE_CURRENT_BINARY_DIR}/launcher_season.h)
file(WRITE ${SEASON_HEADER}.tmp "")
foreach(pair "lights;launcherLights" "hat;launcherHat")
  list(GET pair 0 SEASON_FILE)
  list(GET pair 1 SEASON_NAME)
  set(SEASON_SOURCE ${ROOT}/content/launcher/${SEASON_FILE}.png)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${SEASON_SOURCE})
  file(READ ${SEASON_SOURCE} SEASON_HEX HEX)
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," SEASON_HEX "${SEASON_HEX}")
  file(APPEND ${SEASON_HEADER}.tmp "static const unsigned char ${SEASON_NAME}[] = {${SEASON_HEX}};\n")
endforeach()
configure_file(${SEASON_HEADER}.tmp ${SEASON_HEADER} COPYONLY)

set(LOCALE_HEADER ${CMAKE_CURRENT_BINARY_DIR}/launcher_locales.h)
file(WRITE ${LOCALE_HEADER}.tmp "")
foreach(pair "es;localeEs" "en;localeEn" "pt;localePt" "ru;localeRu" "de;localeDe" "zh;localeZh" "ja;localeJa")
  list(GET pair 0 LOCALE_LANG)
  list(GET pair 1 LOCALE_NAME)
  set(LOCALE_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/locales/${LOCALE_LANG}.json)
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${LOCALE_SOURCE})
  file(READ ${LOCALE_SOURCE} LOCALE_HEX HEX)
  string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," LOCALE_HEX "${LOCALE_HEX}")
  file(APPEND ${LOCALE_HEADER}.tmp "static const unsigned char ${LOCALE_NAME}[] = {\n${LOCALE_HEX}0x00};\n")
endforeach()
configure_file(${LOCALE_HEADER}.tmp ${LOCALE_HEADER} COPYONLY)

function(launcher_target TARGET SHOT)
  if(SHOT)
    set(SKIP EXCLUDE_FROM_ALL)
    set(OUT ${CMAKE_BINARY_DIR}/bin/captura$<0:>)
  else()
    set(SKIP "")
    set(OUT ${CMAKE_BINARY_DIR}/bin$<0:>)
  endif()
  if(APPLE)
    add_executable(${TARGET} MACOSX_BUNDLE ${SKIP} ${SOURCES})
    set_target_properties(${TARGET} PROPERTIES
      OUTPUT_NAME quakezero-launcher
      MACOSX_BUNDLE_BUNDLE_NAME "Quake Zero Launcher"
      MACOSX_BUNDLE_GUI_IDENTIFIER "com.quakeclub.quakezero-launcher"
      MACOSX_BUNDLE_SHORT_VERSION_STRING ${PRODUCT_VERSION}
      MACOSX_BUNDLE_BUNDLE_VERSION ${PRODUCT_VERSION})
    if(LAUNCHER_ICNS)
      target_sources(${TARGET} PRIVATE ${LAUNCHER_ICNS})
      set_source_files_properties(${LAUNCHER_ICNS} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
      get_filename_component(ICNS_NAME ${LAUNCHER_ICNS} NAME)
      set_target_properties(${TARGET} PROPERTIES MACOSX_BUNDLE_ICON_FILE ${ICNS_NAME})
    endif()
    target_sources(${TARGET} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/OFL.txt)
    set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/OFL.txt PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    target_link_options(${TARGET} PRIVATE -dead_strip)
  elseif(WIN32)
    if(SHOT)
      add_executable(${TARGET} ${SKIP} ${SOURCES})
    else()
      add_executable(${TARGET} WIN32 ${SOURCES} launcher.rc)
      target_include_directories(${TARGET} PRIVATE ${ROOT}/misc ${CMAKE_CURRENT_SOURCE_DIR})
      target_link_options(${TARGET} PRIVATE /MANIFEST:NO)
    endif()
    target_compile_definitions(${TARGET} PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_compile_options(${TARGET} PRIVATE /utf-8)
    set_source_files_properties(launcher.c PROPERTIES COMPILE_OPTIONS "/W4")
    target_link_libraries(${TARGET} PRIVATE winhttp ws2_32 shell32 dwmapi advapi32 ole32 oleaut32 uuid user32 gdi32 winmm imm32 version setupapi)
  else()
    add_executable(${TARGET} ${SKIP} ${SOURCES})
    target_compile_options(${TARGET} PRIVATE -ffunction-sections -fdata-sections)
    target_link_options(${TARGET} PRIVATE -Wl,--gc-sections -s)
  endif()
  set_target_properties(${TARGET} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${OUT})
  if(SHOT)
    target_compile_definitions(${TARGET} PRIVATE LAUNCHER_SHOT)
  endif()
  target_compile_definitions(${TARGET} PRIVATE NO_GZIP PRODUCT_VERSION="${PRODUCT_VERSION}")
  target_include_directories(${TARGET} PRIVATE ${CODE}/zlib ${CODE}/libjpeg-turbo ${CODE}/libjpeg-turbo/src ${CMAKE_CURRENT_BINARY_DIR})
  target_link_libraries(${TARGET} PRIVATE SDL3::SDL3-static)
endfunction()

launcher_target(quakezero-launcher OFF)
launcher_target(quakezero-launcher-captura ON)
