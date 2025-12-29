cmake_minimum_required(VERSION 3.16)
project(OccVtkQt5Project LANGUAGES CXX)

# VTK 9 和 OCC 建议使用 C++17 或更高
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 开启 Qt 的 MOC (Meta-Object Compiler) 自动处理
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# -----------------------------------------------------------------------------
# 1. Find Qt5 (关键修改点)
# -----------------------------------------------------------------------------
# VTK 9 的 QVTKOpenGLNativeWidget 需要 Widgets 和 OpenGL 模块
find_package(Qt5 COMPONENTS Core Gui Widgets OpenGL REQUIRED)

# -----------------------------------------------------------------------------
# 2. Find VTK 9.4.3
# -----------------------------------------------------------------------------
find_package(VTK 9.4 REQUIRED)
if (NOT VTK_FOUND)
    message(FATAL_ERROR "VTK not found!")
endif()

# -----------------------------------------------------------------------------
# 3. Find OpenCascade
# -----------------------------------------------------------------------------
# 如果自动查找失败，请使用 cmake -DOpenCASCADE_DIR="..." 指定路径
find_package(OpenCASCADE REQUIRED)
include_directories(${OpenCASCADE_INCLUDE_DIR})

# -----------------------------------------------------------------------------
# Source Files
# -----------------------------------------------------------------------------
set(SOURCES
        src/main.cpp
        src/MainWindow.cpp
        src/MainWindow.h
        src/InpMeshReader.cpp
        src/InpMeshReader.h
        src/VtkMeshDisplay.cpp
        src/VtkMeshDisplay.h
)

# -----------------------------------------------------------------------------
# Executable
# -----------------------------------------------------------------------------
add_executable(${PROJECT_NAME} ${SOURCES})

# -----------------------------------------------------------------------------
# Linking
# -----------------------------------------------------------------------------
target_link_libraries(${PROJECT_NAME} PRIVATE
        Qt5::Widgets
        Qt5::OpenGL
        ${VTK_LIBRARIES}
        # --- OCC 基础库 ---
        TKernel
        TKMath
        TKG2d
        TKG3d
        TKGeomBase
        TKGeomAlgo
        TKService
        TKV3d
        # --- 拓扑与造型库 ---
        TKTopAlgo
        TKPrim
        # --- 关键：布尔运算库 (解决你现在的报错) ---
        TKBO
        # --- 关键：网格离散化库 (IVtk 渲染通常需要它进行三角剖分) ---
        TKMesh
        # --- 桥接库 ---
        TKIVtk
)
# -----------------------------------------------------------------------------
# 自动提取 Qt 运行环境 (windeployqt)
# -----------------------------------------------------------------------------
if(WIN32)
    # 查找 windeployqt.exe 的路径
    # 假设你已经 find_package(Qt5 ...) 成功，Qt5_DIR 通常指向 .../lib/cmake/Qt5
    get_target_property(_qmake_executable Qt5::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin_dir "${_qmake_executable}" DIRECTORY)
    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${_qt_bin_dir}")

    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND "${WINDEPLOYQT_EXECUTABLE}"
                --no-compiler-runtime
                --no-translations
                --no-system-d3d-compiler
                --no-opengl-sw
                "$<TARGET_FILE:${PROJECT_NAME}>"
                COMMENT "Deploying Qt dependencies using windeployqt..."
        )
    endif()
endif()
# VTK 9.x 初始化宏 (防止运行时黑屏或报错)
vtk_module_autoinit(
        TARGETS ${PROJECT_NAME}
        MODULES ${VTK_LIBRARIES}
)
# === 自动部署 Qt5 运行时（Windows）===
if(WIN32 AND NOT CMAKE_CROSSCOMPILING)
    # windeployqt 位于 ${QT_DIR}/bin/windeployqt.exe
    set(WINDEPLOYQT_EXECUTABLE "${QT_DIR_ABS}/bin/windeployqt.exe")

    if(EXISTS "${WINDEPLOYQT_EXECUTABLE}")
        # 根据构建配置选择 --debug 或 --release
        set(DEPLOY_CONFIG "")
        if(CMAKE_BUILD_TYPE STREQUAL "Debug" OR "$<CONFIG>" STREQUAL "Debug")
            # 对于单配置生成器（如 Makefile/Ninja），用 CMAKE_BUILD_TYPE
            # 对于多配置生成器（如 Visual Studio），用 $<CONFIG>
            # 下面使用生成器表达式兼容两者
            set(DEPLOY_ARGS
                    --no-compiler-runtime
                    --dir $<TARGET_FILE_DIR:MyQtApp>
                    $<$<CONFIG:Debug>:--debug>
                    $<$<NOT:$<CONFIG:Debug>>:--release>
                    $<TARGET_FILE:MyQtApp>
            )
        endif()

        add_custom_command(TARGET MyQtApp POST_BUILD
                COMMAND "${WINDEPLOYQT_EXECUTABLE}" ${DEPLOY_ARGS}
                COMMENT "Deploying Qt5 runtime using windeployqt from ${QT_DIR_ABS}..."
        )
    else()
        message(WARNING "windeployqt not found at: ${WINDEPLOYQT_EXECUTABLE}")
    endif()
endif()