qt_add_executable(bytwx-shellprocess-tests shellprocess_tests.cpp ../src/shellprocess.h)
target_include_directories(bytwx-shellprocess-tests PRIVATE ../src)
target_link_libraries(bytwx-shellprocess-tests PRIVATE Qt6::Core Qt6::Test)
add_test(NAME terminal-shellprocess COMMAND bytwx-shellprocess-tests)
