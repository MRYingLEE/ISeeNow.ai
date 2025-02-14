# Install script for directory: /home/runner/work/xeus-private/xeus-private

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "/home/runner/micromamba/envs/xeus-wasm-build/opt/emsdk/upstream/emscripten/cache/sysroot")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "Release")
  endif()
  message(STATUS "Install configuration: \"${CMAKE_INSTALL_CONFIG_NAME}\"")
endif()

# Set the component getting installed.
if(NOT CMAKE_INSTALL_COMPONENT)
  if(COMPONENT)
    message(STATUS "Install component: \"${COMPONENT}\"")
    set(CMAKE_INSTALL_COMPONENT "${COMPONENT}")
  else()
    set(CMAKE_INSTALL_COMPONENT)
  endif()
endif()

# Is this installation the result of a crosscompile?
if(NOT DEFINED CMAKE_CROSSCOMPILING)
  set(CMAKE_CROSSCOMPILING "TRUE")
endif()

# Set path to fallback-tool for dependency-resolution.
if(NOT DEFINED CMAKE_OBJDUMP)
  set(CMAKE_OBJDUMP "/home/runner/micromamba/envs/xeus-wasm-build/bin/llvm-objdump")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE STATIC_LIBRARY FILES "/home/runner/work/xeus-private/xeus-private/build/libxeus.a")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include/xeus" TYPE FILE FILES
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xbase64.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xbasic_fixed_string.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xcomm.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xcontrol_messenger.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xdebugger.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xeus.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xeus_context.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xguid.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xhash.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xhistory_manager.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xinput.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xinterpreter.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xinterpreter2.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xjson.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xkernel.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xkernel_configuration.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xlogger.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xmessage.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xhelper.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xserver.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xstring_utils.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xsystem.hpp"
    "/home/runner/work/xeus-private/xeus-private/include/xeus/xrequest_context.hpp"
    )
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/xeus" TYPE FILE FILES
    "/home/runner/work/xeus-private/xeus-private/build/CMakeFiles/xeusConfig.cmake"
    "/home/runner/work/xeus-private/xeus-private/build/xeusConfigVersion.cmake"
    "/home/runner/work/xeus-private/xeus-private/cmake/FindLibUUID.cmake"
    "/home/runner/work/xeus-private/xeus-private/cmake/WasmBuildOptions.cmake"
    "/home/runner/work/xeus-private/xeus-private/cmake/CompilerWarnings.cmake"
    )
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  if(EXISTS "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/xeus/xeusTargets.cmake")
    file(DIFFERENT _cmake_export_file_changed FILES
         "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/xeus/xeusTargets.cmake"
         "/home/runner/work/xeus-private/xeus-private/build/CMakeFiles/Export/9b080057564ade8f0cef2ea1f2d3686f/xeusTargets.cmake")
    if(_cmake_export_file_changed)
      file(GLOB _cmake_old_config_files "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/xeus/xeusTargets-*.cmake")
      if(_cmake_old_config_files)
        string(REPLACE ";" ", " _cmake_old_config_files_text "${_cmake_old_config_files}")
        message(STATUS "Old export file \"$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/cmake/xeus/xeusTargets.cmake\" will be replaced.  Removing files [${_cmake_old_config_files_text}].")
        unset(_cmake_old_config_files_text)
        file(REMOVE ${_cmake_old_config_files})
      endif()
      unset(_cmake_old_config_files)
    endif()
    unset(_cmake_export_file_changed)
  endif()
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/xeus" TYPE FILE FILES "/home/runner/work/xeus-private/xeus-private/build/CMakeFiles/Export/9b080057564ade8f0cef2ea1f2d3686f/xeusTargets.cmake")
  if(CMAKE_INSTALL_CONFIG_NAME MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
    file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/cmake/xeus" TYPE FILE FILES "/home/runner/work/xeus-private/xeus-private/build/CMakeFiles/Export/9b080057564ade8f0cef2ea1f2d3686f/xeusTargets-release.cmake")
  endif()
endif()

string(REPLACE ";" "\n" CMAKE_INSTALL_MANIFEST_CONTENT
       "${CMAKE_INSTALL_MANIFEST_FILES}")
if(CMAKE_INSTALL_LOCAL_ONLY)
  file(WRITE "/home/runner/work/xeus-private/xeus-private/build/install_local_manifest.txt"
     "${CMAKE_INSTALL_MANIFEST_CONTENT}")
endif()
if(CMAKE_INSTALL_COMPONENT)
  if(CMAKE_INSTALL_COMPONENT MATCHES "^[a-zA-Z0-9_.+-]+$")
    set(CMAKE_INSTALL_MANIFEST "install_manifest_${CMAKE_INSTALL_COMPONENT}.txt")
  else()
    string(MD5 CMAKE_INST_COMP_HASH "${CMAKE_INSTALL_COMPONENT}")
    set(CMAKE_INSTALL_MANIFEST "install_manifest_${CMAKE_INST_COMP_HASH}.txt")
    unset(CMAKE_INST_COMP_HASH)
  endif()
else()
  set(CMAKE_INSTALL_MANIFEST "install_manifest.txt")
endif()

if(NOT CMAKE_INSTALL_LOCAL_ONLY)
  file(WRITE "/home/runner/work/xeus-private/xeus-private/build/${CMAKE_INSTALL_MANIFEST}"
     "${CMAKE_INSTALL_MANIFEST_CONTENT}")
endif()
