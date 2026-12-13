cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(DEFINED ENV{VITASDK})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "toolchain file")
  else()
    message(FATAL_ERROR "Please define VITASDK")
  endif()
endif()

project(SantaStarlightDash LANGUAGES C CXX)
include("${VITASDK}/share/vita.cmake" REQUIRED)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(VITA_APP_NAME "Santa's Starlight Dash")
set(VITA_TITLEID "SNTA00001")
set(VITA_VERSION "01.02")

add_executable(${PROJECT_NAME}
  src/main.cpp
  src/assets.cpp
  src/levels.cpp
  src/game.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
  "${VITASDK}/arm-vita-eabi/include/SDL2"
)

target_compile_options(${PROJECT_NAME} PRIVATE -O2 -Wall -Wextra -Wno-unused-parameter)

target_link_libraries(${PROJECT_NAME}
  SDL2main
  SDL2_image
  SDL2_mixer
  SDL2_ttf
  SDL2
  vorbisfile
  vorbis
  ogg
  opusfile
  opus
  modplug
  xmp-lite
  freetype
  png16
  bz2
  z
  webpdemux
  webp
  sharpyuv
  SceDisplay_stub
  SceCtrl_stub
  SceAudio_stub
  SceAudioIn_stub
  SceGxm_stub
  SceSysmodule_stub
  SceIofilemgr_stub
  SceCommonDialog_stub
  SceTouch_stub
  SceHid_stub
  SceMotion_stub
  ScePower_stub
  SceProcessmgr_stub
  SceAppMgr_stub
  SceAppUtil_stub
  SceHttp_stub
  SceSsl_stub
  SceNetCtl_stub
  SceNet_stub
  pthread
  m
  stdc++
  pthread
)

vita_create_self(${PROJECT_NAME}.self ${PROJECT_NAME} UNCOMPRESSED)

set(VPK_FILES
  FILE sce_sys/icon0.png sce_sys/icon0.png
  FILE sce_sys/livearea/contents/bg.png sce_sys/livearea/contents/bg.png
  FILE sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
  FILE sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
)

file(GLOB_RECURSE ALL_ASSETS RELATIVE "${CMAKE_SOURCE_DIR}" "${CMAKE_SOURCE_DIR}/assets/gfx/*" "${CMAKE_SOURCE_DIR}/assets/audio/*" "${CMAKE_SOURCE_DIR}/assets/fonts/*")
foreach(ASSET_PATH IN LISTS ALL_ASSETS)
  list(APPEND VPK_FILES FILE "${ASSET_PATH}" "${ASSET_PATH}")
endforeach()

vita_create_vpk(${PROJECT_NAME}.vpk ${VITA_TITLEID} ${PROJECT_NAME}.self
  VERSION ${VITA_VERSION}
  NAME ${VITA_APP_NAME}
  ${VPK_FILES}
)
