cmake_minimum_required(VERSION 3.16)
project(TreeBenchCore LANGUAGES CXX)

if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
include(FetchContent)

find_package(nlohmann_json 3.11 QUIET)
if(NOT nlohmann_json_FOUND)
  set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
  set(JSON_Install OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/archive/refs/tags/v3.11.3.tar.gz
  )
  FetchContent_MakeAvailable(nlohmann_json)
endif()

add_library(treebench_core
  src/AVLTree.cpp
  src/BenchmarkRunner.cpp
  src/BST.cpp
  src/JsonLineProtocol.cpp
  src/RedBlackTree.cpp
  src/TreeFactory.cpp
  src/TreeValidator.cpp
  src/WorkloadGenerator.cpp
)
target_include_directories(treebench_core PUBLIC include)
target_link_libraries(treebench_core PRIVATE nlohmann_json::nlohmann_json)

add_executable(treebench_engine
  src/main.cpp
)
target_link_libraries(treebench_engine PRIVATE treebench_core)

if(MSVC)
  target_compile_options(treebench_core PRIVATE /W4 /permissive-)
  target_compile_options(treebench_engine PRIVATE /W4 /permissive-)
else()
  target_compile_options(treebench_core PRIVATE -Wall -Wextra -Wpedantic)
  target_compile_options(treebench_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(BUILD_TESTING)
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
  )
  FetchContent_MakeAvailable(googletest)

  add_executable(bst_tests
    tests/BSTTests.cpp
  )
  target_link_libraries(bst_tests PRIVATE treebench_core GTest::gtest_main)
  if(MSVC)
    target_compile_options(bst_tests PRIVATE /W4 /permissive-)
  else()
    target_compile_options(bst_tests PRIVATE -Wall -Wextra -Wpedantic)
  endif()

  add_test(
    NAME BSTQuickTests
    COMMAND bst_tests --gtest_filter=-BSTLargeWorkloadTest.SortedInsertion200000
  )
  add_test(
    NAME BSTLargeSortedInsertion
    COMMAND bst_tests --gtest_filter=BSTLargeWorkloadTest.SortedInsertion200000
  )
  set_tests_properties(BSTLargeSortedInsertion PROPERTIES TIMEOUT 120 LABELS "stress")

  add_executable(avl_tests
    tests/AVLTreeTests.cpp
  )
  target_link_libraries(avl_tests PRIVATE treebench_core GTest::gtest_main)
  if(MSVC)
    target_compile_options(avl_tests PRIVATE /W4 /permissive-)
  else()
    target_compile_options(avl_tests PRIVATE -Wall -Wextra -Wpedantic)
  endif()

  add_test(NAME AVLTests COMMAND avl_tests --gtest_filter=-AVLLargeWorkloadTest.*)
  add_test(
    NAME AVLLargeWorkloads
    COMMAND avl_tests --gtest_filter=AVLLargeWorkloadTest.*
  )
  set_tests_properties(AVLLargeWorkloads PROPERTIES TIMEOUT 120 LABELS "stress")

  add_executable(red_black_tests
    tests/RedBlackTreeTests.cpp
  )
  target_link_libraries(red_black_tests PRIVATE treebench_core GTest::gtest_main)
  if(MSVC)
    target_compile_options(red_black_tests PRIVATE /W4 /permissive-)
  else()
    target_compile_options(red_black_tests PRIVATE -Wall -Wextra -Wpedantic)
  endif()

  add_test(NAME RedBlackTests COMMAND red_black_tests --gtest_filter=-RedBlackLargeWorkloadTest.*)
  add_test(
    NAME RedBlackLargeWorkloads
    COMMAND red_black_tests --gtest_filter=RedBlackLargeWorkloadTest.*
  )
  set_tests_properties(RedBlackLargeWorkloads PROPERTIES TIMEOUT 120 LABELS "stress")

  add_executable(tree_validator_tests
    tests/TreeValidatorTests.cpp
  )
  target_link_libraries(tree_validator_tests PRIVATE treebench_core GTest::gtest_main)
  if(MSVC)
    target_compile_options(tree_validator_tests PRIVATE /W4 /permissive-)
  else()
    target_compile_options(tree_validator_tests PRIVATE -Wall -Wextra -Wpedantic)
  endif()

  add_test(NAME TreeValidatorTests COMMAND tree_validator_tests)

  add_executable(workload_generator_tests
    tests/WorkloadGeneratorTests.cpp
  )
  target_link_libraries(workload_generator_tests PRIVATE treebench_core GTest::gtest_main)
  if(MSVC)
    target_compile_options(workload_generator_tests PRIVATE /W4 /permissive-)
  else()
    target_compile_options(workload_generator_tests PRIVATE -Wall -Wextra -Wpedantic)
  endif()

  add_test(NAME WorkloadGeneratorTests COMMAND workload_generator_tests)

  add_executable(benchmark_runner_tests
    tests/BenchmarkRunnerTests.cpp
  )
  target_link_libraries(benchmark_runner_tests PRIVATE treebench_core GTest::gtest_main)
  if(MSVC)
    target_compile_options(benchmark_runner_tests PRIVATE /W4 /permissive-)
  else()
    target_compile_options(benchmark_runner_tests PRIVATE -Wall -Wextra -Wpedantic)
  endif()

  add_test(NAME BenchmarkRunnerTests COMMAND benchmark_runner_tests)

  add_executable(json_line_protocol_tests
    tests/JsonLineProtocolTests.cpp
  )
  target_link_libraries(
    json_line_protocol_tests
    PRIVATE treebench_core GTest::gtest_main nlohmann_json::nlohmann_json
  )
  if(MSVC)
    target_compile_options(json_line_protocol_tests PRIVATE /W4 /permissive-)
  else()
    target_compile_options(json_line_protocol_tests PRIVATE -Wall -Wextra -Wpedantic)
  endif()

  add_test(NAME JsonLineProtocolTests COMMAND json_line_protocol_tests)
endif()
