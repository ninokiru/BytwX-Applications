bytwx_app(archivemanager
    SOURCES
        main.cpp  // Archives implementation is header-only (archives.h)
    QML_FILES
        Archives.qml
)
target_include_directories(archivemanager PRIVATE src)
