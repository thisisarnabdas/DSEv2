cmake_minimum_required(VERSION 3.21)
project(DhakaStockExchange VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets Charts)
find_package(SQLite3 REQUIRED)
find_package(GSL REQUIRED)

qt_standard_project_setup()

set(DSE_APP_SOURCES
    src/Money.h
    src/FastDb.h
    src/CardValidator.h
    src/Database.h src/Database.cpp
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

qt_add_executable(dse
    src/main.cpp
    ${DSE_APP_SOURCES}
)

target_link_libraries(dse PRIVATE Qt6::Widgets Qt6::Charts SQLite3::SQLite3 GSL::gsl GSL::gslcblas)

# GUI subsystem on Windows / app bundle on macOS. Console stays on for the banner
# via WIN32_EXECUTABLE OFF; flip to ON for a release build without a console.
set_target_properties(dse PROPERTIES
    WIN32_EXECUTABLE OFF
    MACOSX_BUNDLE ON
    MACOSX_BUNDLE_GUI_IDENTIFIER "bd.dse.app"
)

install(TARGETS dse
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

if(UNIX AND NOT APPLE)
    include(GNUInstallDirs)
    install(FILES bd.dse.app.desktop
        DESTINATION "${CMAKE_INSTALL_DATADIR}/applications"
    )
    install(FILES images/logo.png
        DESTINATION "${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps"
        RENAME bd.dse.app.png
    )
endif()

# Deploy Qt runtime next to the binary (Qt 6.3+).
qt_generate_deploy_app_script(TARGET dse OUTPUT_SCRIPT deploy_script NO_UNSUPPORTED_PLATFORM_ERROR)
install(SCRIPT ${deploy_script})

option(DSE_BUILD_TESTS "Build automated tests" ON)
if(DSE_BUILD_TESTS)
    enable_testing()
    qt_add_executable(dse_verify
        tests/verify.cpp
        ${DSE_APP_SOURCES}
    )
    target_include_directories(dse_verify PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
    target_link_libraries(dse_verify PRIVATE Qt6::Widgets Qt6::Charts SQLite3::SQLite3 GSL::gsl GSL::gslcblas)
    add_test(NAME dse_verify COMMAND dse_verify)
    set_tests_properties(dse_verify PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
