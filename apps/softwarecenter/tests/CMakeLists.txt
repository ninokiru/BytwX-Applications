qt_add_executable(bytwx-packagekit-tests packagekit_tests.cpp ../src/packagekit.h)
target_include_directories(bytwx-packagekit-tests PRIVATE ../src)
target_link_libraries(bytwx-packagekit-tests PRIVATE Qt6::Core Qt6::DBus Qt6::Test)
add_test(NAME softwarecenter-packagekit COMMAND bytwx-packagekit-tests)
