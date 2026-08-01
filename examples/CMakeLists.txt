add_executable(basic_usage basic_usage.cpp)

target_link_libraries(basic_usage PRIVATE CallMeMaybe::cmm)

set_target_properties(basic_usage PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

if(BUILD_TESTING)
    add_test(NAME basic_usage COMMAND basic_usage)
endif()
