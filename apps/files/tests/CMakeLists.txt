qt_add_executable(bytwx-filemodel-tests filemodel_tests.cpp ../src/filemodel.cpp ../src/filemodel.h)
target_include_directories(bytwx-filemodel-tests PRIVATE ../src)
target_link_libraries(bytwx-filemodel-tests PRIVATE Qt6::Core Qt6::Gui Qt6::Test)
add_test(NAME files-filemodel COMMAND bytwx-filemodel-tests)
