cmake_minimum_required(VERSION 3.22)
project(CustomBuffers LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(
    preloader
    GIT_REPOSITORY https://github.com/LiteLDev/preloader-android.git
    GIT_TAG 0.2.2
)
FetchContent_MakeAvailable(preloader)

add_library(CustomBuffers SHARED
    src/main.cpp
    src/gl_hooks.cpp
    src/screen_buffer.cpp
    src/shadow_buffer.cpp
)
target_compile_features(CustomBuffers PRIVATE cxx_std_20)
target_include_directories(CustomBuffers PRIVATE include)
target_link_libraries(CustomBuffers PRIVATE preloader log android EGL GLESv3)
set_target_properties(CustomBuffers PROPERTIES
    OUTPUT_NAME "CustomBuffers"
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES
)
