bytwx_app(calculator
    SOURCES
        main.cpp
        src/parser.cpp
        src/evaluator.h
    QML_FILES
        Calculator.qml
)
target_include_directories(calculator PRIVATE src)
