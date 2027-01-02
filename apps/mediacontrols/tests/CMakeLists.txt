qt_add_executable(bytwx-mpris-tests mpris_tests.cpp ../src/mpris.h)
target_include_directories(bytwx-mpris-tests PRIVATE ../src)
target_link_libraries(bytwx-mpris-tests PRIVATE Qt6::Core Qt6::DBus Qt6::Test)
add_test(NAME mediacontrols-mpris COMMAND bytwx-mpris-tests)
