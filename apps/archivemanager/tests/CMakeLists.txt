qt_add_executable(bytwx-archives-tests archives_tests.cpp ../src/archives.h)
target_include_directories(bytwx-archives-tests PRIVATE ../src)
target_link_libraries(bytwx-archives-tests PRIVATE Qt6::Core Qt6::Test)
add_test(NAME archives-roundtrip COMMAND bytwx-archives-tests)
