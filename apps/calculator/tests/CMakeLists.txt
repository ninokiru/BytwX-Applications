qt_add_executable(bytwx-calculator-tests parser_tests.cpp ../src/parser.cpp)
target_include_directories(bytwx-calculator-tests PRIVATE ../src)
target_link_libraries(bytwx-calculator-tests PRIVATE Qt6::Core Qt6::Gui Qt6::Test)
add_test(NAME calculator-parser COMMAND bytwx-calculator-tests)
