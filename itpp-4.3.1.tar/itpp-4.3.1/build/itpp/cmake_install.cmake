# Install script for directory: /Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/itpp

# Set the install prefix
if(NOT DEFINED CMAKE_INSTALL_PREFIX)
  set(CMAKE_INSTALL_PREFIX "/Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/itpp-install")
endif()
string(REGEX REPLACE "/$" "" CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}")

# Set the install configuration name.
if(NOT DEFINED CMAKE_INSTALL_CONFIG_NAME)
  if(BUILD_TYPE)
    string(REGEX REPLACE "^[^A-Za-z0-9_]+" ""
           CMAKE_INSTALL_CONFIG_NAME "${BUILD_TYPE}")
  else()
    set(CMAKE_INSTALL_CONFIG_NAME "")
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
  set(CMAKE_CROSSCOMPILING "FALSE")
endif()

# Set path to fallback-tool for dependency-resolution.
if(NOT DEFINED CMAKE_OBJDUMP)
  set(CMAKE_OBJDUMP "/Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/bin/objdump")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE SHARED_LIBRARY FILES
    "/Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/build/itpp/libitpp.8.2.1.dylib"
    "/Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/build/itpp/libitpp.8.dylib"
    )
  foreach(file
      "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/libitpp.8.2.1.dylib"
      "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/lib/libitpp.8.dylib"
      )
    if(EXISTS "${file}" AND
       NOT IS_SYMLINK "${file}")
      execute_process(COMMAND "/usr/bin/install_name_tool"
        -id "libitpp.8.dylib"
        "${file}")
      if(CMAKE_INSTALL_DO_STRIP)
        execute_process(COMMAND "/Applications/Xcode.app/Contents/Developer/Toolchains/XcodeDefault.xctoolchain/usr/bin/strip" -x "${file}")
      endif()
    endif()
  endforeach()
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib" TYPE SHARED_LIBRARY FILES "/Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/build/itpp/libitpp.dylib")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include" TYPE DIRECTORY FILES "/Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/itpp" FILES_MATCHING REGEX "/[^/]*\\.h$")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include/itpp" TYPE FILE FILES "/Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/build/itpp/config.h")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/include/itpp" TYPE FILE FILES "/Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/build/itpp/itexports.h")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/share/itpp" TYPE FILE FILES
    "/Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/extras/itsave.m"
    "/Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/extras/itload.m"
    "/Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/extras/pyitpp.py"
    )
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/share/doc/itpp" TYPE DIRECTORY FILES "/Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/build/html")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/bin" TYPE FILE PERMISSIONS OWNER_READ OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE FILES "/Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/build/itpp-config")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/share/man/man1" TYPE FILE FILES "/Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/build/itpp-config.1")
endif()

if(CMAKE_INSTALL_COMPONENT STREQUAL "Unspecified" OR NOT CMAKE_INSTALL_COMPONENT)
  file(INSTALL DESTINATION "${CMAKE_INSTALL_PREFIX}/lib/pkgconfig" TYPE FILE FILES "/Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/build/itpp.pc")
endif()

string(REPLACE ";" "\n" CMAKE_INSTALL_MANIFEST_CONTENT
       "${CMAKE_INSTALL_MANIFEST_FILES}")
if(CMAKE_INSTALL_LOCAL_ONLY)
  file(WRITE "/Users/hsindelin/Desktop/Fucking_Stupid_SIG/SIG/itpp-4.3.1.tar/itpp-4.3.1/build/itpp/install_local_manifest.txt"
     "${CMAKE_INSTALL_MANIFEST_CONTENT}")
endif()
