# laz r.
# 12/5/2026 4:58p
# CMakeLists for BagelGame engine
#

file(GLOB_RECURSE ENGINE_SRC CONFIGURE_DEPENDS src/*.cpp)
add_library(engine STATIC ${ENGINE_SRC})
target_include_directories(engine PUBLIC include)
target_include_directories(engine PRIVATE ${stb_SOURCE_DIR})
target_link_libraries(engine PUBLIC SDL3::SDL3 SDL3_image::SDL3_image nlohmann_json::nlohmann_json EnTT::EnTT imgui miniaudio)