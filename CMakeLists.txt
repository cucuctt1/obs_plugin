cmake_minimum_required(VERSION 3.20)
project(obs-announcement VERSION 1.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# ─── Local SDK paths ───
set(OBS_SDK_PATH "${CMAKE_SOURCE_DIR}/obs-sdk" CACHE PATH "Path to OBS SDK headers")
set(OBS_LIB_PATH "${CMAKE_SOURCE_DIR}/obs-sdk/lib" CACHE PATH "Path to OBS import libraries")

include(FetchContent)

# ─── nlohmann/json (header-only, auto-fetch if not installed) ───
find_package(nlohmann_json QUIET)
if(NOT nlohmann_json_FOUND)
    message(STATUS "nlohmann_json not found — auto-fetching via FetchContent")
    FetchContent_Declare(json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG v3.11.3
    )
    FetchContent_MakeAvailable(json)
endif()

# ─── gumbo-parser (HTML5 parser, pure C99) ───
FetchContent_Declare(gumbo
    GIT_REPOSITORY https://github.com/google/gumbo-parser.git
    GIT_TAG        v0.10.1
)
FetchContent_GetProperties(gumbo)
if(NOT gumbo_POPULATED)
    FetchContent_Populate(gumbo)
    set(GUMBO_SRC ${gumbo_SOURCE_DIR}/src)
    add_library(gumbo STATIC
        ${GUMBO_SRC}/parser.c
        ${GUMBO_SRC}/string_piece.c
        ${GUMBO_SRC}/utf8.c
        ${GUMBO_SRC}/string_buffer.c
        ${GUMBO_SRC}/char_ref.c
        ${GUMBO_SRC}/error.c
        ${GUMBO_SRC}/tag.c
        ${GUMBO_SRC}/tokenizer.c
        ${GUMBO_SRC}/attribute.c
        ${GUMBO_SRC}/util.c
        ${GUMBO_SRC}/vector.c
    )
    target_include_directories(gumbo BEFORE PUBLIC ${CMAKE_SOURCE_DIR}/cmake)
    target_include_directories(gumbo PUBLIC ${GUMBO_SRC})
    if(MSVC)
        target_compile_definitions(gumbo PRIVATE _CRT_SECURE_NO_WARNINGS)
    endif()
endif()

# ─── Source files ───
set(SOURCES
    src/plugin-main.cpp
    src/twitch-api.cpp
    src/twitch-scraper.cpp
    src/auth-manager.cpp
    src/settings.cpp
    src/template-engine.cpp
    src/twitter-intent.cpp
    src/browser-launcher.cpp
    src/auto-announcer.cpp
    src/utils/url-encoding.cpp
    src/utils/char-counter.cpp
    src/utils/http-client.cpp
)

set(HEADERS
    src/plugin-main.hpp
    src/twitch-api.hpp
    src/twitch-scraper.hpp
    src/auth-manager.hpp
    src/settings.hpp
    src/template-engine.hpp
    src/twitter-intent.hpp
    src/browser-launcher.hpp
    src/auto-announcer.hpp
    src/utils/url-encoding.hpp
    src/utils/char-counter.hpp
    src/utils/http-client.hpp
)

# ─── Plugin library ───
add_library(${PROJECT_NAME} MODULE ${SOURCES} ${HEADERS})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${OBS_SDK_PATH}/libobs
    ${OBS_SDK_PATH}/libobs/graphics
    ${OBS_SDK_PATH}/libobs/media-io
    ${OBS_SDK_PATH}/libobs/util
    ${OBS_SDK_PATH}/libobs/callback
    ${OBS_SDK_PATH}/UI/obs-frontend-api
)

# ─── Link OBS libraries (always present on any OBS install) ───
target_link_libraries(${PROJECT_NAME} PRIVATE
    "${OBS_LIB_PATH}/obs.lib"
    "${OBS_LIB_PATH}/obs-frontend-api.lib"
    gumbo
)

# ─── Platform: Windows — WinHTTP (built into OS, no extra DLLs) ───
if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        winhttp
        shell32
    )
    set_target_properties(${PROJECT_NAME} PROPERTIES
        PREFIX ""
        SUFFIX ".dll"
    )
# ─── Platform: macOS/Linux — libcurl (system library) ───
else()
    find_package(CURL REQUIRED)
    target_include_directories(${PROJECT_NAME} PRIVATE ${CURL_INCLUDE_DIRS})
    target_link_libraries(${PROJECT_NAME} PRIVATE ${CURL_LIBRARIES})

    if(APPLE)
        set_target_properties(${PROJECT_NAME} PROPERTIES PREFIX "" SUFFIX ".so")
    else()
        set_target_properties(${PROJECT_NAME} PROPERTIES PREFIX "" SUFFIX ".so")
    endif()
endif()

# ─── nlohmann/json ───
if(nlohmann_json_FOUND)
    target_link_libraries(${PROJECT_NAME} PRIVATE nlohmann_json::nlohmann_json)
else()
    target_link_libraries(${PROJECT_NAME} PRIVATE nlohmann_json)
endif()

target_compile_definitions(${PROJECT_NAME} PRIVATE
    $<$<CONFIG:Debug>:DEBUG>
    PLUGIN_VERSION="${PROJECT_VERSION}"
    _CRT_SECURE_NO_WARNINGS
)

# ─── Install ───
install(TARGETS ${PROJECT_NAME}
    RUNTIME DESTINATION obs-plugins/64bit
    LIBRARY DESTINATION obs-plugins/64bit
)
install(DIRECTORY data/ DESTINATION data/obs-plugins/${PROJECT_NAME})
