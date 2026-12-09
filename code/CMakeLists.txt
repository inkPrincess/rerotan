add_subdirectory(core)

if(RERO_BUILD_APP)
  add_subdirectory(game)
endif()

if(RERO_BUILD_TESTS)
  add_subdirectory(tests)
endif()