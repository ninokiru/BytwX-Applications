# Archives implementation is header-only (archives.h).
bytwx_app(archivemanager
    SOURCES
        main.cpp
    QML_FILES
        Archives.qml
)
target_include_directories(archivemanager PRIVATE src)
