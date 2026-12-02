# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Debug")
  file(REMOVE_RECURSE
  "CMakeFiles/Tree_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/Tree_autogen.dir/ParseCache.txt"
  "CMakeFiles/tree_core_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/tree_core_autogen.dir/ParseCache.txt"
  "Tree_autogen"
  "tree_core_autogen"
  )
endif()
