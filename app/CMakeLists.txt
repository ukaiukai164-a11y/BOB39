add_library(bob39_app STATIC
    controller.cpp
    ../p1h/common/buttons.cpp
    ../p1h/common/display.cpp
    ../p1h/common/render.cpp
    ../p1h/common/session_ui.cpp
)
target_include_directories(bob39_app PUBLIC .. ../p1h/common)
target_link_libraries(bob39_app PUBLIC bob39_core)
target_compile_features(bob39_app PUBLIC cxx_std_17)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    # All providers deriving from SessionUi must use the same RTTI setting.
    target_compile_options(bob39_app PUBLIC $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti> PRIVATE -Wall -Wextra -Wpedantic -fno-exceptions)
endif()
