bytwx_app(softwarecenter
    SOURCES
        main.cpp
        src/packagekit.h
    QML_FILES
        SoftwareCenter.qml
)
target_include_directories(softwarecenter PRIVATE src)
