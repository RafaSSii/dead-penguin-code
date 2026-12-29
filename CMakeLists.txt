cmake_minimum_required(VERSION 3.21)
project(DeadPenguinCode LANGUAGES CXX RC)

if(NOT WIN32 OR NOT MSVC)
  message(FATAL_ERROR "O Dead Penguin Code usa a API do Windows e é compilado com o MSVC.")
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)
add_compile_options(/utf-8 /MP /EHsc)
add_compile_definitions(UNICODE _UNICODE)

file(GLOB SCINTILLA CONFIGURE_DEPENDS third_party/scintilla/src/*.cxx third_party/scintilla/win32/*.cxx)
list(FILTER SCINTILLA EXCLUDE REGEX "ScintillaDLL")
add_library(scintilla STATIC ${SCINTILLA})
target_link_libraries(scintilla PRIVATE usp10)
target_include_directories(scintilla PUBLIC third_party/scintilla/include PRIVATE third_party/scintilla/src)
# GDI em vez de Direct2D: menos memória, e o texto fica igual ao do gVim
target_compile_definitions(scintilla PRIVATE DISABLE_D2D)

file(GLOB LEXILLA CONFIGURE_DEPENDS third_party/lexilla/src/*.cxx third_party/lexilla/lexers/*.cxx third_party/lexilla/lexlib/*.cxx)
add_library(lexilla STATIC ${LEXILLA})
target_include_directories(lexilla PUBLIC third_party/lexilla/include PRIVATE third_party/lexilla/lexlib third_party/scintilla/include)

add_executable(dpcode WIN32 src/main.cpp src/editor.cpp src/languages.cpp src/theme.cpp src/icons.cpp res/app.rc)
file(GLOB FONTES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/third_party/jetbrains-mono/*.ttf)
set_source_files_properties(res/app.rc PROPERTIES OBJECT_DEPENDS
  "${FONTES};${CMAKE_SOURCE_DIR}/src/languages.conf;${CMAKE_SOURCE_DIR}/res/app.ico;${CMAKE_SOURCE_DIR}/res/app.manifest")
target_compile_options(dpcode PRIVATE $<$<COMPILE_LANGUAGE:CXX>:/W4>)
target_link_options(dpcode PRIVATE /MANIFEST:NO)
target_link_libraries(dpcode PRIVATE scintilla lexilla comctl32 comdlg32 dwmapi gdi32 imm32 msimg32 ole32 oleaut32
  shell32 shlwapi user32 uxtheme uuid advapi32)
