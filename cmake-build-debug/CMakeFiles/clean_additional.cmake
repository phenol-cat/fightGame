# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles\\fight_game_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\fight_game_autogen.dir\\ParseCache.txt"
  "fight_game_autogen"
  )
endif()
