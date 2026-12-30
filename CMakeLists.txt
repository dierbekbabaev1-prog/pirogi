cmake_minimum_required(VERSION 3.18)
project(PIROGI C ASM)

find_package(SDL2 REQUIRED)

add_executable(${PROJECT_NAME} src/main.c src/game.c src/draw.c src/gfx.c src/sys.c src/data.S)
set_source_files_properties(src/data.S PROPERTIES
    COMPILE_OPTIONS "-Wa,-I,${CMAKE_CURRENT_SOURCE_DIR}/data"
    OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/data/data.bin")
target_include_directories(${PROJECT_NAME} PRIVATE src ${SDL2_INCLUDE_DIRS})

if(TARGET SDL2::SDL2main)
    target_link_libraries(${PROJECT_NAME} PRIVATE SDL2::SDL2main)
endif()
if(TARGET SDL2::SDL2)
    target_link_libraries(${PROJECT_NAME} PRIVATE SDL2::SDL2)
elseif(TARGET SDL2::SDL2-static)
    target_link_libraries(${PROJECT_NAME} PRIVATE SDL2::SDL2-static)
else()
    target_link_libraries(${PROJECT_NAME} PRIVATE ${SDL2_LIBRARIES})
endif()
target_link_libraries(${PROJECT_NAME} PRIVATE m)

if(PSP)
    create_pbp_file(
        TARGET ${PROJECT_NAME}
        TITLE "PIROGI.EXE"
        ICON_PATH ${CMAKE_CURRENT_SOURCE_DIR}/psp/ICON0.PNG
        BACKGROUND_PATH ${CMAKE_CURRENT_SOURCE_DIR}/psp/PIC1.PNG
        PREVIEW_PATH NULL
        VERSION 01.00)
endif()
