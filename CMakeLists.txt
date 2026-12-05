cmake_minimum_required(VERSION 3.20)
project(fitslens VERSION 1.0.1 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Runtime C++ statique : la DLL ne dépend pas des redistribuables VC++.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_compile_definitions(UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
add_compile_options(/W4 /utf-8 /permissive-)

# Coeur indépendant de COM : lecture FITS, débayérisation, étirement.
add_library(fitscore STATIC
    src/fits_reader.cpp
    src/debayer.cpp
    src/stretch.cpp
    src/render.cpp
)
target_include_directories(fitscore PUBLIC src)

# Extension shell (thumbnail handler).
add_library(fitslens SHARED
    src/dllmain.cpp
    src/FitsThumbProvider.cpp
    src/fitslens.def
    src/version.rc
)
# Version de la DLL (lue aussi par l'installeur) : modifier project(VERSION ...) ci-dessus.
target_compile_definitions(fitslens PRIVATE
    FT_VER_MAJOR=${PROJECT_VERSION_MAJOR}
    FT_VER_MINOR=${PROJECT_VERSION_MINOR}
    FT_VER_PATCH=${PROJECT_VERSION_PATCH}
    FT_VER_STR="${PROJECT_VERSION}")
target_link_libraries(fitslens PRIVATE fitscore shlwapi shell32 ole32 gdi32 advapi32)

# Outil en ligne de commande pour tester sans l'Explorateur.
add_executable(fitslens_cli tools/fitslens_cli.cpp)
target_link_libraries(fitslens_cli PRIVATE fitscore windowscodecs ole32 shlwapi gdi32)

# Scripts d'installation copiés à côté de la DLL.
foreach(script register.bat unregister.bat rebuild_cache.bat)
    add_custom_command(TARGET fitslens POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                ${CMAKE_SOURCE_DIR}/scripts/${script} $<TARGET_FILE_DIR:fitslens>/${script})
endforeach()
