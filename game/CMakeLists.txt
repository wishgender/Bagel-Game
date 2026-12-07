# laz r.
# 12/5/2026 5:00p
# CMakeLists for BagelGame
#

add_executable(game src/main.cpp)
target_link_libraries(game PRIVATE engine)
add_custom_command(TARGET game POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:game>/assets)