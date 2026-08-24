add_executable(unit_tests test_codesim.cpp)
target_include_directories(unit_tests PRIVATE ${CMAKE_SOURCE_DIR}/include)
add_test(NAME unit_tests COMMAND unit_tests)
