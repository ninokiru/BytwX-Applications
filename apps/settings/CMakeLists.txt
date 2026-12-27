bytwx_app(settings
    SOURCES
        main.cpp
        src/platformstate.cpp
    QML_FILES
        SettingsApp.qml
)
target_include_directories(settings PRIVATE src)
