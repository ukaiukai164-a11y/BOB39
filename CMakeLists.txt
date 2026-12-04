cmake_minimum_required(VERSION 3.17)
project(bob39_host LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_subdirectory(core)
add_subdirectory(app)
add_subdirectory(p1h)

add_executable(dice_test tests/dice_test.cpp)
target_link_libraries(dice_test PRIVATE bob39_core)
add_test(NAME dice_bigint COMMAND ${Python3_EXECUTABLE}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/dice_oracle.py $<TARGET_FILE:dice_test>)

add_executable(test_codec tests/codec.cpp)
target_link_libraries(test_codec PRIVATE bob39_core)
add_test(NAME codecs COMMAND test_codec)
add_test(NAME wordlists COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/codec_words.py)

add_executable(check_vectors tests/reference/check_vectors.cpp)
target_link_libraries(check_vectors PRIVATE bob39_core)
add_test(NAME reference_vectors COMMAND check_vectors ${CMAKE_CURRENT_SOURCE_DIR}/tests/reference/vectors.tsv)

add_executable(test_app tests/app.cpp)
target_link_libraries(test_app PRIVATE bob39_app)
add_test(NAME app COMMAND test_app ${CMAKE_CURRENT_SOURCE_DIR}/tests/reference/vectors.tsv)
