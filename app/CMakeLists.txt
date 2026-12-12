find_package(Qt6 6.4 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)
# Optional: with Qt Multimedia the question bank can take photos with the camera.
find_package(Qt6 6.6 QUIET COMPONENTS Multimedia)

qt_standard_project_setup()

# Android needs a version code that grows with every release; CI passes its run number.
set(QUANTPREP_VERSION_CODE 1 CACHE STRING "Android versionCode")

qt_add_executable(QuantPrep src/main.cpp)

set(QUANTPREP_QML_FILES
    qml/Main.qml
    qml/Theme.qml
    qml/PageBackground.qml
    qml/HomePage.qml
    qml/ZetamacPage.qml
    qml/QuestionBankPage.qml
    qml/QuestionDetailPage.qml
    qml/QuestionEditPage.qml
    qml/ImportPage.qml
    qml/StatsPage.qml
    qml/GameCard.qml
    qml/AppIcon.qml
    qml/NavigationBar.qml
    qml/NumericKeypad.qml
    qml/KeypadButton.qml
    qml/TimerBar.qml
    qml/StatTile.qml
    qml/SectionCard.qml
    qml/RangeRow.qml
    qml/LineChart.qml
    qml/AccentButton.qml
    qml/ResultHeader.qml
    qml/HighlightText.qml
    qml/PageColumn.qml
    qml/PlayingCard.qml
    qml/CardRow.qml
    qml/PokerHomePage.qml
    qml/PokerTablePage.qml
    qml/PokerSeat.qml
    qml/PokerActionButton.qml
    qml/PokerDrillsPage.qml
    qml/PokerDrillPage.qml
    qml/PokerLearnPage.qml
    qml/PokerChapterPage.qml
    qml/PokerStatsPage.qml
    qml/PokerHandPage.qml
    qml/PokerSettingsPage.qml
    qml/PokerRangesPage.qml
    qml/BalloonPage.qml
    qml/EightyPage.qml
    qml/AnswerKeypad.qml
    qml/QuizPage.qml
    qml/MarketPage.qml
    qml/EtfPage.qml
    qml/MemoryPage.qml
    qml/PhotoViewerPage.qml
    qml/ScoreSection.qml
    qml/OptionsPage.qml
    qml/BettingPage.qml
    qml/MultitaskPage.qml
    qml/OrderBookPage.qml
    qml/BookLadder.qml
    qml/FermiPage.qml
    qml/DrillPlay.qml
    qml/DailyPage.qml
    qml/ReviewPage.qml
    qml/GameCatalog.qml
    qml/GameHeader.qml
    qml/ActionScaffold.qml
    qml/PlayHeader.qml
    qml/ChoiceChips.qml
    qml/SegmentedChoice.qml
    qml/SettingsPage.qml
    qml/EstimatePage.qml
    qml/StatsSprintPage.qml
    qml/MatrixPage.qml
    qml/MatrixFigure.qml
)
if(Qt6Multimedia_FOUND)
    list(APPEND QUANTPREP_QML_FILES qml/CameraPage.qml)
endif()

# Serve every QML file from the module root so the module and the files'
# own directory are the same import scope.
foreach(qml_file IN LISTS QUANTPREP_QML_FILES)
    get_filename_component(qml_name ${qml_file} NAME)
    set_source_files_properties(${qml_file} PROPERTIES QT_RESOURCE_ALIAS ${qml_name})
endforeach()
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
set_source_files_properties(qml/GameCatalog.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(QuantPrep
    URI QuantPrep
    VERSION 1.0
    RESOURCE_PREFIX /qt/qml
    # Keep the module directory from clashing with the executable of the same name.
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml/QuantPrep
    QML_FILES ${QUANTPREP_QML_FILES}
    RESOURCES
        data/questions.json
        icons/icon.png
        fonts/DejaVuSans.ttf
        fonts/DejaVuSans-Bold.ttf
    SOURCES
        src/timedgame.h src/timedgame.cpp
        src/zetamacgame.h src/zetamacgame.cpp
        src/statsstore.h src/statsstore.cpp
        src/questionbank.h src/questionbank.cpp
        src/deviceinsets.h src/deviceinsets.cpp
        src/pokerdata.h src/pokerdata.cpp
        src/pokergame.h src/pokergame.cpp
        src/pokerdrill.h src/pokerdrill.cpp
        src/balloongame.h src/balloongame.cpp
        src/eightygame.h src/eightygame.cpp
        src/quizgame.h src/quizgame.cpp
        src/marketmaker.h src/marketmaker.cpp
        src/etftrader.h src/etftrader.cpp
        src/backup.h src/backup.cpp
        src/optionsgame.h src/optionsgame.cpp
        src/bettinggame.h src/bettinggame.cpp
        src/multitaskgame.h src/multitaskgame.cpp
        src/orderbookgame.h src/orderbookgame.cpp
        src/fermigame.h src/fermigame.cpp
        src/estimationgame.h src/estimationgame.cpp
        src/statssprintgame.h src/statssprintgame.cpp
        src/matrixgame.h src/matrixgame.cpp
        src/dayclock.h
        src/bookview.h src/bookview.cpp
        src/drillrunner.h src/drillrunner.cpp
        src/mistakedeck.h src/mistakedeck.cpp
        src/reviewsession.h src/reviewsession.cpp
        src/dailyworkout.h src/dailyworkout.cpp
        src/appsettings.h src/appsettings.cpp
)

if(Qt6Multimedia_FOUND)
    target_link_libraries(QuantPrep PRIVATE Qt6::Multimedia)
    target_compile_definitions(QuantPrep PRIVATE QUANTPREP_HAS_CAMERA)
    if(ANDROID AND COMMAND qt_add_android_permission)
        qt_add_android_permission(QuantPrep NAME android.permission.CAMERA)
    endif()
    # iOS links plugins statically, and Qt's FFmpeg media backend needs FFmpeg libraries that the iOS
    # Qt packages don't ship, so the link fails. Use Apple's AVFoundation backend there instead.
    if(IOS)
        if(TARGET Qt6::QFFmpegMediaPlugin)
            qt_import_plugins(QuantPrep EXCLUDE Qt6::QFFmpegMediaPlugin)
        endif()
        if(TARGET Qt6::QDarwinMediaPlugin)
            qt_import_plugins(QuantPrep INCLUDE Qt6::QDarwinMediaPlugin)
        endif()
    endif()
endif()

target_include_directories(QuantPrep PRIVATE src)
target_compile_definitions(QuantPrep PRIVATE QUANTPREP_VERSION="${PROJECT_VERSION}")
target_link_libraries(QuantPrep PRIVATE
    quantcore
    holdem_core
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
)

set_target_properties(QuantPrep PROPERTIES
    OUTPUT_NAME QuantPrep
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_GUI_IDENTIFIER io.github.quantprep
    MACOSX_BUNDLE_BUNDLE_NAME "Toilet Trading"
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    WIN32_EXECUTABLE TRUE
    QT_ANDROID_PACKAGE_NAME io.github.quantprep
    QT_ANDROID_VERSION_NAME ${PROJECT_VERSION}
    QT_ANDROID_VERSION_CODE ${QUANTPREP_VERSION_CODE}
    QT_ANDROID_PACKAGE_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/android
)

if(MSVC)
    target_compile_options(QuantPrep PRIVATE /utf-8)
endif()

if(WIN32)
    # The exe's icon (gold 13 on blue); see tools/make_icon.py.
    target_sources(QuantPrep PRIVATE windows/QuantPrep.rc)
endif()

if(IOS)
    # App icon (gold 13 on blue) as an Xcode asset catalog; see tools/make_icon.py.
    target_sources(QuantPrep PRIVATE ios/Assets.xcassets)
    set_source_files_properties(ios/Assets.xcassets PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(QuantPrep PROPERTIES
        XCODE_ATTRIBUTE_ASSETCATALOG_COMPILER_APPICON_NAME AppIcon
        XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2"
        # The name under the icon; the target, bundle id and data folders keep the QuantPrep name.
        XCODE_ATTRIBUTE_INFOPLIST_KEY_CFBundleDisplayName "Toilet Trading"
        # Usage descriptions for the camera and photo library (question-bank photos). Xcode merges these
        # into the Info.plist that Qt generates.
        XCODE_ATTRIBUTE_GENERATE_INFOPLIST_FILE YES
        XCODE_ATTRIBUTE_INFOPLIST_KEY_NSCameraUsageDescription "Take photos of your working and answers for the question bank."
        XCODE_ATTRIBUTE_INFOPLIST_KEY_NSPhotoLibraryUsageDescription "Add photos of your working and answers to the question bank."
        # Show the app's Documents folder (where backups are saved) in the Files app.
        XCODE_ATTRIBUTE_INFOPLIST_KEY_UIFileSharingEnabled YES
        XCODE_ATTRIBUTE_INFOPLIST_KEY_LSSupportsOpeningDocumentsInPlace YES)
endif()

# Android packages the app with the apk target instead (there it is a shared library).
if(NOT ANDROID)
    include(GNUInstallDirs)
    install(TARGETS QuantPrep
        BUNDLE DESTINATION .
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()
