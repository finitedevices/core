cmake_minimum_required(VERSION 3.25)

project(core-compositor
    VERSION 0.1.0
    LANGUAGES C
)

include(GNUInstallDirs)
find_package(Freetype REQUIRED)
find_package(ICU REQUIRED COMPONENTS uc)
find_package(harfbuzz REQUIRED)

file(GLOB SOURCES
    src/*.h
    src/*.c
)

add_executable(core-compositor ${SOURCES})

target_link_libraries(core-compositor PRIVATE Freetype::Freetype)
target_link_libraries(core-compositor PRIVATE ICU::uc)
target_link_libraries(core-compositor PRIVATE harfbuzz::harfbuzz)

if(CORE_SIM)
    target_compile_definitions(core-compositor PRIVATE CORE_SIM)
endif()

if(CORE_EVENT_NATIVE)
    target_compile_definitions(core-compositor PRIVATE CORE_EVENT_NATIVE)
endif()

if(CORE_DISP_FB)
    target_compile_definitions(core-compositor PRIVATE CORE_DISP_FB="${CORE_DISP_FB}")
endif()

if(CORE_DISP_SDL2)
    find_package(SDL2 REQUIRED CONFIG COMPONENTS SDL2)
    target_link_libraries(core-compositor PRIVATE SDL2::SDL2)

    target_compile_definitions(core-compositor PRIVATE CORE_DISP_SDL2 CORE_EVENT_SDL2)

    if(CORE_DISP_SDL2_SCALE)
        target_compile_definitions(core-compositor PRIVATE CORE_DISP_SDL2_SCALE=${CORE_DISP_SDL2_SCALE})
    endif()
endif()

install(TARGETS core-compositor
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)