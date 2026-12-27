bytwx_app(files
    SOURCES
        main.cpp
        src/filemodel.cpp
    QML_FILES
        Files.qml
)
target_include_directories(files PRIVATE src)
