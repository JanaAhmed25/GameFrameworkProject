cmake_minimum_required(VERSION 3.16)
project(XO_GUI VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

set(PROJECT_SOURCES
    main.cpp
    mainWindow.h
    mainWindow.cpp
    ../BoardGame_Framework.h
    ../Diamond_Game.h
    ../Diamond_Game.cpp
    ../five_by_five.h
    ../five_by_five.cpp
    ../FourByFour_Game.h
    ../FourByFour_Game.cpp
    ../FourInRow_Game.h
    ../FourInRow_Game.cpp
    ../Infinity_Game.h
    ../Infinity_Game.cpp
    ../MemoryXO_Game.h
    ../MemoryXO_Game.cpp
    ../Misère_Game.h
    ../Misère_Game.cpp
    ../NumericalBoard.h
    ../NumericalBoard.cpp
    ../Pyramid_Game.h
    ../Pyramid_Game.cpp
    ../SUS_Game.h
    ../SUS_Game.cpp
    ../word_tic_tac.h
    ../word_tic_tac.cpp
)

qt_add_executable(XO_GUI
    MANUAL_FINALIZATION
    ${PROJECT_SOURCES}
)

target_include_directories(XO_GUI PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
)

target_link_libraries(XO_GUI PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../dic.txt")
    add_custom_command(TARGET XO_GUI POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/../dic.txt"
            "$<TARGET_FILE_DIR:XO_GUI>/dic.txt"
    )
endif()

qt_finalize_executable(XO_GUI)