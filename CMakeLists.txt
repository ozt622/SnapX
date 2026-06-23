cmake_minimum_required(VERSION 3.21)
project(SnapX VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Qt6
find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

set(SOURCES
    src/main.cpp
    src/app/Application.cpp
    src/app/Config.cpp
    src/app/SettingsDialog.cpp
    src/hotkey/GlobalHotkeyManager.cpp
    src/tray/SystemTray.cpp
    src/service/PythonServiceManager.cpp
    src/capture/CaptureScreen.cpp
    src/capture/CaptureToolbar.cpp
    src/pin/PinWindow.cpp
    src/pin/PinManager.cpp
    src/pin/Logger.cpp
    src/annotation/AnnotationCanvas.cpp
    src/annotation/AnnotationToolbar.cpp
    src/annotation/items/RectItem.cpp
    src/annotation/items/EllipseItem.cpp
    src/annotation/items/ArrowItem.cpp
    src/annotation/items/PenItem.cpp
    src/annotation/items/TextItem.cpp
    src/annotation/commands/AddItemCommand.cpp
    src/annotation/commands/MoveItemCommand.cpp
    src/ocr/OCRClient.cpp
    src/ocr/OCRResultDialog.cpp
    src/translate/TranslateClient.cpp
    src/utils/ImageUtil.cpp
    src/utils/ScreenUtil.cpp
)

set(HEADERS
    src/app/Application.h
    src/app/Config.h
    src/app/SettingsDialog.h
    src/hotkey/GlobalHotkeyManager.h
    src/tray/SystemTray.h
    src/service/PythonServiceManager.h
    src/capture/CaptureScreen.h
    src/capture/CaptureToolbar.h
    src/pin/PinWindow.h
    src/pin/PinManager.h
    src/pin/Logger.h
    src/annotation/AnnotationCanvas.h
    src/annotation/AnnotationToolbar.h
    src/annotation/items/AnnotationItem.h
    src/annotation/items/RectItem.h
    src/annotation/items/EllipseItem.h
    src/annotation/items/ArrowItem.h
    src/annotation/items/PenItem.h
    src/annotation/items/TextItem.h
    src/annotation/commands/AddItemCommand.h
    src/annotation/commands/MoveItemCommand.h
    src/ocr/OCRClient.h
    src/ocr/OCRResultDialog.h
    src/translate/TranslateClient.h
    src/utils/ImageUtil.h
    src/utils/ScreenUtil.h
)

set(RESOURCES
    resources/resources.qrc
)

add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS} ${RESOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(${PROJECT_NAME} PRIVATE
    Qt6::Widgets
    Qt6::Network
)

# Windows-specific: hide console window
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
endif()

# Copy Python service to build dir (exclude .venv, __pycache__)
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/python_service
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/python_service/main.py
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/python_service/main.py
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/python_service/config.py
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/python_service/config.py
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/python_service/ocr_service.py
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/python_service/ocr_service.py
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/python_service/translate_service.py
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/python_service/translate_service.py
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_CURRENT_SOURCE_DIR}/python_service/requirements.txt
        $<TARGET_FILE_DIR:${PROJECT_NAME}>/python_service/requirements.txt
    COMMENT "Copying Python service files..."
)
