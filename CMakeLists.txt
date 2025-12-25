cmake_minimum_required(VERSION 3.10)
project(FruitNinjaCpp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找依赖库
find_package(OpenCV REQUIRED)
find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)
find_package(SDL2_mixer REQUIRED)


option(USE_MEDIAPIPE "使用 MediaPipe 进行姿态检测" ON)

if(USE_MEDIAPIPE)
    if(NOT DEFINED MEDIAPIPE_ROOT)
        set(MEDIAPIPE_ROOT "$ENV{MEDIAPIPE_ROOT}")
    endif()
    
    if(MEDIAPIPE_ROOT)
        message(STATUS "使用 MediaPipe: ${MEDIAPIPE_ROOT}")
        include_directories(${MEDIAPIPE_ROOT})
        link_directories(${MEDIAPIPE_ROOT}/bazel-bin)
    else()
        add_definitions(-DNO_MEDIAPIPE)
        set(USE_MEDIAPIPE OFF)
    endif()
else()
    add_definitions(-DNO_MEDIAPIPE)
endif()

# 包含目录
include_directories(${CMAKE_SOURCE_DIR}/include)
include_directories(${OpenCV_INCLUDE_DIRS})
include_directories(${SDL2_INCLUDE_DIRS})
include_directories(${SDL2_IMAGE_INCLUDE_DIRS})
include_directories(${SDL2_MIXER_INCLUDE_DIRS})

# 源文件
set(SOURCES
    src/main.cpp
    src/Game.cpp
    src/Fruit.cpp
    src/KnifeTrail.cpp
    src/PoseController.cpp
    src/ResourceManager.cpp
    src/Explosion.cpp
    src/MainMenu.cpp
    src/FruitGame.cpp
)

# 创建可执行文件
add_executable(${PROJECT_NAME} ${SOURCES})

# 链接库
target_link_libraries(${PROJECT_NAME}
    ${OpenCV_LIBS}
    ${SDL2_LIBRARIES}
    ${SDL2_IMAGE_LIBRARIES}
    ${SDL2_MIXER_LIBRARIES}
)

# MediaPipe 链接库
if(USE_MEDIAPIPE AND MEDIAPIPE_ROOT)
    # MediaPipe 需要链接的库（根据实际构建情况调整）
    # 注意：这些库名可能需要根据实际构建的 MediaPipe 版本调整
    target_link_libraries(${PROJECT_NAME}
        mediapipe
        absl::base
        absl::strings
        protobuf::libprotobuf
    )
endif()

# Windows特定设置
if(WIN32)
    add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:SDL2::SDL2>
        $<TARGET_FILE:SDL2_image::SDL2_image>
        $<TARGET_FILE:SDL2_mixer::SDL2_mixer>
        $<TARGET_FILE_DIR:${PROJECT_NAME}>
    )
endif()

# 设置输出目录
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

