# The following lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.16)
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
# "Trim" the build. Include the minimal set of components, main, and anything it depends on.
idf_build_set_property(MINIMAL_BUILD ON)

include_directories(${CMAKE_CURRENT_LIST_DIR}/main/conf)

file(GLOB_RECURSE _DRV_INC
     LIST_DIRECTORIES true
     ${CMAKE_CURRENT_LIST_DIR}/main/driver/*)

foreach(_item ${_DRV_INC})
    if(IS_DIRECTORY ${_item})
        list(APPEND DRV_INCLUDE_DIRS ${_item})
    endif()
endforeach()

include_directories(${DRV_INCLUDE_DIRS})

file(GLOB_RECURSE _DRV_INC_DEMOS
     LIST_DIRECTORIES true
     ${CMAKE_CURRENT_LIST_DIR}/main/demos/*)

foreach(_item ${_DRV_INC_DEMOS})
    if(IS_DIRECTORY ${_item})
        list(APPEND DRV_DEMOS_DIRS ${_item})
    endif()
endforeach()

include_directories(${DRV_DEMOS_DIRS})

file(GLOB_RECURSE _DRV_LVGL_DEMOS
     LIST_DIRECTORIES true
     ${CMAKE_CURRENT_LIST_DIR}/main/lvgl_output/*)

foreach(_item ${_DRV_LVGL_DEMOS})
    if(IS_DIRECTORY ${_item})
        list(APPEND DRV_LVGL_DIRS ${_item})
    endif()
endforeach()

include_directories(${DRV_LVGL_DIRS})


file(GLOB_RECURSE _DRV_MENU_DEMOS
     LIST_DIRECTORIES true
     ${CMAKE_CURRENT_LIST_DIR}/main/menu/*)

foreach(_item ${_DRV_MENU_DEMOS})
    if(IS_DIRECTORY ${_item})
        list(APPEND DRV_MENU_DIRS ${_item})
    endif()
endforeach()

include_directories(${DRV_MENU_DIRS})

file(GLOB_RECURSE _DRV_SETTING_DEMOS
     LIST_DIRECTORIES true
     ${CMAKE_CURRENT_LIST_DIR}/main/setting_lvgl/*)

foreach(_item ${_DRV_SETTING_DEMOS})
    if(IS_DIRECTORY ${_item})
        list(APPEND DRV_SETTING_DIRS ${_item})
    endif()
endforeach()

include_directories(${DRV_SETTING_DIRS})


project(test)
