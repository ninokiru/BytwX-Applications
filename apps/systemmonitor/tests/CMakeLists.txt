qt_add_executable(bytwx-proc-tests proc_tests.cpp ../src/procparser.cpp)
target_include_directories(bytwx-proc-tests PRIVATE ../src)
target_link_libraries(bytwx-proc-tests PRIVATE Qt6::Core Qt6::Test)
add_test(NAME systemmonitor-proc COMMAND bytwx-proc-tests)
