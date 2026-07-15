cmake_minimum_required(VERSION 3.15)
project(DummyDataGenerator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
  nlohmann_json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

add_executable(dummy_data_generator
  src/main.cpp
  src/Config.cpp
  src/Generator.cpp
  src/DateUtil.cpp
)

target_include_directories(dummy_data_generator PRIVATE src)
target_link_libraries(dummy_data_generator PRIVATE nlohmann_json::nlohmann_json)

enable_testing()

add_executable(test_config
  tests/test_config.cpp
  src/Config.cpp
  src/DateUtil.cpp
)
target_include_directories(test_config PRIVATE src tests)
target_link_libraries(test_config PRIVATE nlohmann_json::nlohmann_json)

add_executable(test_generator
  tests/test_generator.cpp
  src/Config.cpp
  src/Generator.cpp
  src/DateUtil.cpp
)
target_include_directories(test_generator PRIVATE src tests)
target_link_libraries(test_generator PRIVATE nlohmann_json::nlohmann_json)

add_executable(test_e2e tests/test_e2e.cpp)
target_include_directories(test_e2e PRIVATE tests)
target_link_libraries(test_e2e PRIVATE nlohmann_json::nlohmann_json)

add_test(NAME config COMMAND test_config)
add_test(NAME generator COMMAND test_generator)
add_test(NAME e2e COMMAND test_e2e $<TARGET_FILE:dummy_data_generator>)
