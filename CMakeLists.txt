cmake_minimum_required(VERSION 3.20)
project(GPUOpsMonitor VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find Qt6
find_package(Qt6 REQUIRED COMPONENTS Widgets Charts Core)

# nlohmann/json - header only (bundled in third_party/)
set(JSON_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/third_party" CACHE PATH "nlohmann/json include directory")

# Sources
set(SOURCES
    src/main.cpp
    src/collectors/gpu_nvidia.cpp
    src/collectors/gpu_dxgi.cpp
    src/collectors/gpu_process_mem.cpp
    src/collectors/host_collector.cpp
    src/collectors/process_collector.cpp
    src/collectors/collector_state.cpp
    src/core/alert_engine.cpp
    src/core/history.cpp
    src/core/settings.cpp
    src/core/audit_log.cpp
    src/ui/mainwindow.cpp
    src/ui/widgets.cpp
    src/ui/dashboard_tab.cpp
    src/ui/gpus_tab.cpp
    src/ui/processes_tab.cpp
    src/ui/alerts_tab.cpp
    src/ui/settings_tab.cpp
)

set(HEADERS
    src/models/types.h
    src/collectors/gpu_nvidia.h
    src/collectors/gpu_dxgi.h
    src/collectors/gpu_process_mem.h
    src/collectors/host_collector.h
    src/collectors/process_collector.h
    src/collectors/collector_state.h
    src/core/alert_engine.h
    src/core/history.h
    src/core/settings.h
    src/core/audit_log.h
    src/ui/mainwindow.h
    src/ui/widgets.h
    src/ui/theme.h
    src/ui/dashboard_tab.h
    src/ui/gpus_tab.h
    src/ui/processes_tab.h
    src/ui/alerts_tab.h
    src/ui/settings_tab.h
)

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${JSON_INCLUDE_DIR}
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Widgets
    Qt6::Charts
    Qt6::Core
)

# NVML loaded dynamically at runtime via LoadLibrary - no static linking needed

# Windows SDK libraries
if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        dxgi
        gdi32
        psapi
        pdh
        iphlpapi
        advapi32
        ole32
    )
    target_compile_definitions(${PROJECT_NAME} PRIVATE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        UNICODE
        _UNICODE
    )
endif()
