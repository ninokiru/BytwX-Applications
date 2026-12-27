bytwx_app(systemmonitor
    SOURCES
        main.cpp
        src/procparser.cpp
        src/processmodel.cpp
    QML_FILES
        Monitor.qml
)
target_include_directories(systemmonitor PRIVATE src)
