cmake_minimum_required(VERSION 3.16)
project(vuprs_client VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Network Test Svg)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ENABLE_THREADS OFF CACHE BOOL "" FORCE)
set(ENABLE_OPENMP OFF CACHE BOOL "" FORCE)
set(DISABLE_FORTRAN ON CACHE BOOL "" FORCE)
add_subdirectory(3rdparty/fftw3 EXCLUDE_FROM_ALL)

add_library(vuprs_client_core STATIC
    core/frame_protocol.cpp
    core/fibonacci.cpp
    core/waveform_buffer.cpp
    core/app_config.cpp
    core/file_logger.cpp
    core/parameter_limits.cpp
    core/inference_utils.cpp
    core/update_checker.cpp
    net/control_client.cpp
    record/vbf_format.cpp
    record/vbf_reader.cpp
    record/vbf_csv.cpp
    record/scan_format.cpp
    record/scan_reader.cpp
    record/scan_csv.cpp
    record/scan_recording_writer.cpp
    record/recording_naming.cpp
    record/recording_writer.cpp
)
target_include_directories(vuprs_client_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(vuprs_client_core PUBLIC Qt6::Core Qt6::Network)
if(NOT MSVC)
    target_compile_options(vuprs_client_core PRIVATE -Wall -Wextra)
endif()

add_executable(vuprs_client
    app/main.cpp
    ui/main_window.cpp
    ui/app_icon.cpp
    ui/i18n.cpp
    ui/dialogs/about_dialog.cpp
    ui/dialogs/settings_dialog.cpp
    ui/dialogs/time_range_dialog.cpp
    ui/widgets/waveform_widget.cpp
    ui/widgets/spectrum_widget.cpp
    ui/widgets/hemisphere_widget.cpp
    ui/widgets/inference_bar_widget.cpp
    ui/widgets/panel_card.cpp
    ui/widgets/toggle_switch.cpp
    ui/widgets/watermark.cpp
    ui/theme.cpp
    ui/icons.qrc
)
target_include_directories(vuprs_client PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/3rdparty/fftw3/api
    ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(vuprs_client PRIVATE vuprs_client_core Qt6::Widgets Qt6::Svg fftw3)
if(WIN32)
    set(APP_ICON_PATH "${CMAKE_CURRENT_SOURCE_DIR}/ui/icons/app_icon.ico")
    configure_file(app/windows/vuprs_client.rc.in ${CMAKE_CURRENT_BINARY_DIR}/vuprs_client.rc @ONLY)
    target_sources(vuprs_client PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/vuprs_client.rc)
    set_target_properties(vuprs_client PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
if(NOT MSVC)
    target_compile_options(vuprs_client PRIVATE -Wall -Wextra)
endif()

configure_file(docs/client_config.json ${CMAKE_CURRENT_BINARY_DIR}/client_config.json COPYONLY)
configure_file(app/version.h.in ${CMAKE_CURRENT_BINARY_DIR}/app_version.h @ONLY)

include(CTest)
if(BUILD_TESTING)
    add_executable(vuprs_client_tests tests/client_tests.cpp)
    target_link_libraries(vuprs_client_tests PRIVATE vuprs_client_core Qt6::Test)
    if(NOT MSVC)
        target_compile_options(vuprs_client_tests PRIVATE -Wall -Wextra)
    endif()
    add_test(NAME vuprs_client_tests COMMAND vuprs_client_tests)
endif()
