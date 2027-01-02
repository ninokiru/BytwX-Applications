qt_add_executable(bytwx-platformstate-tests platformstate_tests.cpp ../src/platformstate.cpp ../src/platformstate.h)
target_include_directories(bytwx-platformstate-tests PRIVATE ../src)
target_link_libraries(bytwx-platformstate-tests PRIVATE Qt6::Core Qt6::DBus Qt6::Test)
add_test(NAME settings-platformstate COMMAND bytwx-platformstate-tests)
