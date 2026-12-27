bytwx_app(mediacontrols
    SOURCES
        main.cpp
        src/mpris.h
    QML_FILES
        MediaControls.qml
)
target_include_directories(mediacontrols PRIVATE src)
