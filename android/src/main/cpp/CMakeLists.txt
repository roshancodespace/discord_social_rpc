cmake_minimum_required(VERSION 3.22.1)
project(discord_social_rpc_bridge LANGUAGES CXX)

add_library(discord_social_rpc_bridge SHARED
    discord_rpc_bridge.cpp
)

find_library(log-lib log)

target_link_libraries(discord_social_rpc_bridge
    ${log-lib}
    dl
)

# Keep 16 KB page alignment matching Android 15+ and Discord Social SDK 1.11.
target_link_options(discord_social_rpc_bridge PRIVATE "-Wl,-z,max-page-size=16384")
