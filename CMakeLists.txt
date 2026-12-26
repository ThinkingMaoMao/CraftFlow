cmake_minimum_required(VERSION 3.21)

project(CraftFlow VERSION 0.1.0 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Network Widgets)

qt_add_library(craftflow_core STATIC
    src/core/Models.h
    src/core/Models.cpp
    src/core/AiModels.h
    src/core/AiModels.cpp
    src/core/ExpertTeam.h
    src/core/ExpertTeam.cpp
    src/core/DataImportService.h
    src/core/DataImportService.cpp
    src/core/SimulationService.h
    src/core/SimulationService.cpp
    src/core/ApiInquiryService.h
    src/core/ApiInquiryService.cpp
    src/core/CraftFlowService.h
    src/core/CraftFlowService.cpp
    src/infra/FileRepository.h
    src/infra/FileRepository.cpp
    src/infra/AccountService.h
    src/infra/AccountService.cpp
)

target_include_directories(craftflow_core PUBLIC src)
target_link_libraries(craftflow_core PUBLIC Qt6::Core Qt6::Network)
target_compile_definitions(craftflow_core PUBLIC NOMINMAX)

qt_add_executable(CraftFlow WIN32
    src/main.cpp
    src/ui/Components.h
    src/ui/Components.cpp
    src/ui/ExpertWorkspace.h
    src/ui/ExpertWorkspace.cpp
    src/ui/ManagementPages.h
    src/ui/ManagementPages.cpp
    src/ui/LoginDialog.h
    src/ui/LightPalette.h
    src/ui/LoginDialog.cpp
    src/ui/ClickSoundPlayer.h
    src/ui/ClickSoundPlayer.cpp
    resources.qrc
    src/ui/MainWindow.h
    src/ui/MainWindow.cpp
    src/app.rc
)
target_link_libraries(CraftFlow PRIVATE craftflow_core Qt6::Widgets)
if(WIN32)
    target_link_libraries(CraftFlow PRIVATE winmm)
endif()

add_executable(craftflow_tests
    tests/test_core.cpp
)
target_link_libraries(craftflow_tests PRIVATE craftflow_core Qt6::Core)

if(MSVC)
    target_compile_options(craftflow_core PRIVATE /utf-8 /W4 /permissive-)
    target_compile_options(CraftFlow PRIVATE /utf-8 /W4 /permissive-)
    target_compile_options(craftflow_tests PRIVATE /utf-8 /W4 /permissive-)
endif()

file(COPY "${CMAKE_SOURCE_DIR}/data" DESTINATION "${CMAKE_BINARY_DIR}")

add_custom_command(TARGET CraftFlow POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/data/runtime"
    COMMENT "Preparing CraftFlow data directory"
)

