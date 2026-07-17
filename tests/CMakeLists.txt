add_executable(muforge_tests
  test_core.c
)

target_link_libraries(muforge_tests PRIVATE muforge::muforge)

muforge_set_warnings(muforge_tests)
muforge_enable_sanitizers(muforge_tests)

add_test(NAME muforge.core COMMAND muforge_tests)

if(MUFORGE_BUILD_CPP_TEST)
  enable_language(CXX)

  add_executable(muforge_cpp_test
    test_cpp.cpp
  )

  target_compile_features(muforge_cpp_test PRIVATE cxx_std_11)
  target_link_libraries(muforge_cpp_test PRIVATE muforge::muforge)

  muforge_set_warnings(muforge_cpp_test)
  muforge_enable_sanitizers(muforge_cpp_test)

  add_test(NAME muforge.cpp COMMAND muforge_cpp_test)
endif()
