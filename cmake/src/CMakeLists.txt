# 收集 functions 下所有 cpp
file(GLOB FUNC_SRC
    ${CMAKE_CURRENT_SOURCE_DIR}/functions/*.cpp
)

# 头文件路径
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# 查找 OpenCV
find_package(OpenCV REQUIRED)

# 查找线程库
find_package(Threads REQUIRED)

# 生成可执行程序
add_executable(use
    main.cpp
    ${FUNC_SRC}
)

# 链接库
target_link_libraries(use
    ${OpenCV_LIBS}
    Threads::Threads
)

# 输出目录
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)