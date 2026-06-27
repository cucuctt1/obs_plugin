# FindOBS.cmake
# Locate the OBS Studio SDK for building plugins.
#
# This module defines:
#   OBS_FOUND          - True if OBS SDK was found
#   OBS_INCLUDE_DIRS   - Include directories for libobs
#   OBS_LIBRARIES      - Libraries to link against
#   OBS_FRONTEND_API_INCLUDE_DIRS - Include dirs for obs-frontend-api
#
# Usage:
#   set(OBS_SDK_PATH "C:/obs-studio" CACHE PATH "OBS SDK root")
#   find_package(OBS REQUIRED)

if(NOT OBS_SDK_PATH)
    if(WIN32)
        set(OBS_SDK_PATH "C:/obs-studio" CACHE PATH "Path to OBS Studio SDK")
    elseif(APPLE)
        set(OBS_SDK_PATH "/Library/obs-studio" CACHE PATH "Path to OBS Studio SDK")
    else()
        set(OBS_SDK_PATH "/usr/include/obs" CACHE PATH "Path to OBS Studio SDK")
    endif()
endif()

# Look for libobs headers
find_path(OBS_INCLUDE_DIR
    NAMES obs.h obs-module.h
    PATHS
        ${OBS_SDK_PATH}/libobs
        ${OBS_SDK_PATH}/include
        ${OBS_SDK_PATH}
    PATH_SUFFIXES obs
    DOC "libobs include directory"
)

# Look for obs-frontend-api headers
find_path(OBS_FRONTEND_INCLUDE_DIR
    NAMES obs-frontend-api.h
    PATHS
        ${OBS_SDK_PATH}/UI/obs-frontend-api
        ${OBS_SDK_PATH}/obs-frontend-api
        ${OBS_SDK_PATH}/include
    DOC "obs-frontend-api include directory"
)

# Look for libobs library
find_library(OBS_LIBRARY
    NAMES obs
    PATHS
        ${OBS_SDK_PATH}/build/libobs
        ${OBS_SDK_PATH}/lib
    PATH_SUFFIXES Debug Release
    DOC "libobs library"
)

# Look for obs-frontend-api library
find_library(OBS_FRONTEND_LIBRARY
    NAMES obs-frontend-api
    PATHS
        ${OBS_SDK_PATH}/build/UI/obs-frontend-api
        ${OBS_SDK_PATH}/lib
    PATH_SUFFIXES Debug Release
    DOC "obs-frontend-api library"
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(OBS
    REQUIRED_VARS OBS_INCLUDE_DIR OBS_LIBRARY
    VERSION_VAR OBS_VERSION
)

if(OBS_FOUND)
    set(OBS_INCLUDE_DIRS ${OBS_INCLUDE_DIR})
    set(OBS_FRONTEND_API_INCLUDE_DIRS ${OBS_FRONTEND_INCLUDE_DIR})
    set(OBS_LIBRARIES ${OBS_LIBRARY})
    if(OBS_FRONTEND_LIBRARY)
        list(APPEND OBS_LIBRARIES ${OBS_FRONTEND_LIBRARY})
    endif()

    mark_as_advanced(OBS_INCLUDE_DIR OBS_LIBRARY OBS_FRONTEND_INCLUDE_DIR OBS_FRONTEND_LIBRARY)
endif()
