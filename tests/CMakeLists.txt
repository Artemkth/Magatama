add_executable(engine_smoke engine_smoke.cpp)
target_link_libraries(engine_smoke PRIVATE magatama)
add_test(NAME engine_smoke COMMAND engine_smoke)
set_tests_properties(engine_smoke PROPERTIES SKIP_RETURN_CODE 77)
add_test(NAME engine_invalid_device COMMAND engine_smoke --invalid-device)

add_executable(grid_abstraction_tests grid_abstraction_tests.cpp)
target_link_libraries(grid_abstraction_tests PRIVATE magatama)
add_test(NAME grid_abstraction_tests COMMAND grid_abstraction_tests)
