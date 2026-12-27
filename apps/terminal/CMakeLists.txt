bytwx_app(terminal
    SOURCES
        main.cpp
        src/shellprocess.h
    QML_FILES
        Terminal.qml
)
target_include_directories(terminal PRIVATE src)
