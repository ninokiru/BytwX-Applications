bytwx_app(archivemanager
    SOURCES
        main.cpp
        src/archives.cpp
    QML_FILES
        Archives.qml
)
target_include_directories(archivemanager PRIVATE src)
