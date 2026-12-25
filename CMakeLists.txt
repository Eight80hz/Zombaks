cmake_minimum_required(VERSION 3.16)
project(ZombieV VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB source_files
    "src/*.cpp"
    "src/Blur/*.cpp"
    "src/LightEngine/*.cpp"
    "src/Props/*.cpp"
    "src/System/*.cpp"
    "src/UnitedEngine/*.cpp"
    "src/Weapons/*.cpp"
)

find_package(SFML 2.5 REQUIRED COMPONENTS audio graphics window system)

if(WIN32)
    add_executable(${PROJECT_NAME} WIN32 ${source_files})
else()
    add_executable(${PROJECT_NAME} ${source_files})
endif()

target_include_directories(${PROJECT_NAME} PRIVATE "include")
target_link_libraries(${PROJECT_NAME} PRIVATE sfml-system sfml-window sfml-graphics sfml-audio)

if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE sfml-main)
    if(MINGW)
        target_link_options(${PROJECT_NAME} PRIVATE -static-libgcc -static-libstdc++ -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic)
    endif()
elseif(UNIX)
    target_link_libraries(${PROJECT_NAME} PRIVATE pthread)
endif()

# Copy data dir alongside the binary
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/data DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
