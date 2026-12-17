cmake_minimum_required(VERSION 3.22)
include(qpm_defines.cmake)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

project(${COMPILE_ID})

option(LU_UI "Settings menu + calibration (needs BSML)" ON)
option(LU_SCROLL "Scrollable settings page (turn OFF if CreateScrollableSettingsContainer does not compile)" ON)
option(LU_MAINMENU "Entry in the main-menu Mods list (skipped automatically if BSML has no matching overload)" ON)
option(LU_PAUSE "Panel in the pause menu (needs LU_UI)" ON)

file(GLOB_RECURSE INLINE_HOOK_C ${EXTERN_DIR}/includes/beatsaber-hook/shared/inline-hook/*.c)
file(GLOB_RECURSE INLINE_HOOK_CPP ${EXTERN_DIR}/includes/beatsaber-hook/shared/inline-hook/*.cpp)

add_library(${COMPILE_ID} SHARED src/main.cpp ${INLINE_HOOK_C} ${INLINE_HOOK_CPP})
target_include_directories(${COMPILE_ID} PRIVATE src)
if(LU_UI)
  target_sources(${COMPILE_ID} PRIVATE src/ui.cpp)
  target_compile_definitions(${COMPILE_ID} PRIVATE LU_UI=1)
  if(LU_MAINMENU)
    target_compile_definitions(${COMPILE_ID} PRIVATE LU_MAINMENU=1)
  endif()
  if(LU_SCROLL)
    target_compile_definitions(${COMPILE_ID} PRIVATE LU_SCROLL=1)
  endif()
  if(LU_PAUSE)
    target_sources(${COMPILE_ID} PRIVATE src/pause.cpp)
    target_compile_definitions(${COMPILE_ID} PRIVATE LU_PAUSE=1)
  endif()
endif()

target_include_directories(${COMPILE_ID} PRIVATE .)
target_include_directories(${COMPILE_ID} SYSTEM PRIVATE ${EXTERN_DIR}/includes)
target_include_directories(${COMPILE_ID} PRIVATE ${SHARED_DIR})

target_compile_definitions(${COMPILE_ID} PRIVATE MOD_ID="${MOD_ID}" VERSION="${MOD_VERSION}")
target_compile_options(${COMPILE_ID} PRIVATE -frtti -fexceptions -O2)

include(extern.cmake)

target_link_libraries(${COMPILE_ID} PRIVATE log android)
