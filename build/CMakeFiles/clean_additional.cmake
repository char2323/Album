# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "Album_autogen"
  "CMakeFiles/Album_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/Album_autogen.dir/ParseCache.txt"
  )
endif()
