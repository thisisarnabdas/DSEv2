cmake_minimum_required(VERSION 3.21)
project(DSEv2 VERSION 2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Charts Network)
find_package(SQLite3 REQUIRED)
find_package(GSL REQUIRED)

qt_standard_project_setup()

set(DSEV2_APP_SOURCES
    src/Money.h
    src/FastDb.h
    src/CardValidator.h
    src/Database.h src/Database.cpp
    src/DseLiveFeed.h src/DseLiveFeed.cpp
    src/MarketSimulator.h src/MarketSimulator.cpp
    src/PriceChartWidget.h src/PriceChartWidget.cpp
    src/PortfolioChartWidget.h src/PortfolioChartWidget.cpp
    src/MarketBarChartWidget.h src/MarketBarChartWidget.cpp
    src/Theme.h src/Theme.cpp
    src/MainWindow.h src/MainWindow.cpp
    src/LandingPage.h src/LandingPage.cpp
    src/LoginPage.h src/LoginPage.cpp
    src/SignupPage.h src/SignupPage.cpp
    src/DashboardPage.h src/DashboardPage.cpp
    src/AdminPage.h src/AdminPage.cpp
    src/AddFundsDialog.h src/AddFundsDialog.cpp
    src/CompanyDialog.h src/CompanyDialog.cpp
    resources.qrc
)

qt_add_executable(DSEv2
    src/main.cpp
    ${DSEV2_APP_SOURCES}
)

target_link_libraries(DSEv2 PRIVATE Qt6::Widgets Qt6::Charts Qt6::Network SQLite3::SQLite3 GSL::gsl GSL::gslcblas)

option(DSEV2_HIDE_CONSOLE "Hide Windows console window (GUI subsystem)" OFF)
option(DSEV2_DEPLOY_QT_RUNTIME "Run Qt runtime deployment during install" ON)

# GUI subsystem on Windows when DSEV2_HIDE_CONSOLE=ON / app bundle on macOS.
# Console stays on by default for the banner via DSEV2_HIDE_CONSOLE=OFF.
set_target_properties(DSEv2 PROPERTIES
    WIN32_EXECUTABLE ${DSEV2_HIDE_CONSOLE}
    MACOSX_BUNDLE ON
    MACOSX_BUNDLE_GUI_IDENTIFIER "bd.dsev2.app"
)

install(TARGETS DSEv2
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

if(UNIX AND NOT APPLE)
    include(GNUInstallDirs)
    install(FILES bd.dsev2.app.desktop
        DESTINATION "${CMAKE_INSTALL_DATADIR}/applications"
    )
    install(FILES images/logo.png
        DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps"
        RENAME bd.dsev2.app.png
    )
endif()

if(DSEV2_DEPLOY_QT_RUNTIME)
    # Deploy Qt runtime next to the binary (Qt 6.3+).
    qt_generate_deploy_app_script(TARGET DSEv2 OUTPUT_SCRIPT deploy_script NO_UNSUPPORTED_PLATFORM_ERROR)
    install(SCRIPT ${deploy_script})
endif()

option(DSEV2_BUILD_TESTS "Build automated tests" ON)
if(DSEV2_BUILD_TESTS)
    enable_testing()
    qt_add_executable(dsev2_verify
        tests/verify.cpp
        ${DSEV2_APP_SOURCES}
    )
    target_include_directories(dsev2_verify PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_libraries(dsev2_verify PRIVATE Qt6::Widgets Qt6::Charts Qt6::Network SQLite3::SQLite3 GSL::gsl GSL::gslcblas)
    add_test(NAME dsev2_verify COMMAND dsev2_verify)
    set_tests_properties(dsev2_verify PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
