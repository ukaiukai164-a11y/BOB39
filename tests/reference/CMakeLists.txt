cmake_minimum_required(VERSION 3.16)
project(bob39_host_oracles LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Host-only executables for checking public fixtures and pinned upstream behavior.
# gc-sections drops unused Monero wallet functions and their transitive dependencies.
add_compile_options(-ffunction-sections -fdata-sections)
add_link_options(-Wl,--gc-sections)
set(legacy "${REFS}/monero")
set(wallet "${REFS}/monero-polyseed")
set(poly "${REFS}/polyseed")
add_subdirectory("${poly}" polyseed EXCLUDE_FROM_ALL)

add_executable(legacy_reference legacy.cpp
    "${legacy}/src/mnemonics/electrum-words.cpp"
    "${legacy}/contrib/epee/src/wipeable_string.cpp"
    "${legacy}/contrib/epee/src/memwipe.c"
    "${legacy}/external/easylogging++/easylogging++.cc")
target_include_directories(legacy_reference PRIVATE
    "${legacy}/src" "${legacy}/contrib/epee/include" "${legacy}/external/easylogging++")
target_compile_definitions(legacy_reference PRIVATE AUTO_INITIALIZE_EASYLOGGINGPP)

add_library(reference_utf8proc STATIC "${wallet}/external/utf8proc/utf8proc.c")
target_include_directories(reference_utf8proc PUBLIC "${wallet}/external/utf8proc")
find_package(OpenSSL REQUIRED COMPONENTS Crypto)
add_executable(poly_reference poly.c)
target_include_directories(poly_reference PRIVATE "${REFS}")
target_link_libraries(poly_reference PRIVATE polyseed_static reference_utf8proc OpenSSL::Crypto)

add_executable(wallet_reference wallet.cpp
    "${wallet}/src/mnemonics/electrum-words.cpp"
    "${wallet}/contrib/epee/src/wipeable_string.cpp"
    "${wallet}/contrib/epee/src/mlocker.cpp"
    "${wallet}/contrib/epee/src/memwipe.c"
    "${wallet}/external/easylogging++/easylogging++.cc"
    "${wallet}/src/mnemonics/polyseed/polyseed.cpp"
    "${wallet}/src/mnemonics/polyseed/pbkdf2.c")
target_include_directories(wallet_reference PRIVATE
    "${wallet}/src" "${wallet}/contrib/epee/include" "${wallet}/external/easylogging++"
    "${wallet}/external/utf8proc" "${wallet}/external/rapidjson/include" "${REFS}")
target_compile_definitions(wallet_reference PRIVATE AUTO_INITIALIZE_EASYLOGGINGPP)
target_link_libraries(wallet_reference PRIVATE polyseed_static reference_utf8proc sodium)
