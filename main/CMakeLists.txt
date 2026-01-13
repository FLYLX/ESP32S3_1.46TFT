file(GLOB_RECURSE _DRIVER_SRCS
     RELATIVE ${CMAKE_CURRENT_LIST_DIR}
     driver/*.c driver/*.cpp)  

file(GLOB_RECURSE _DEMOS_SRCS
     RELATIVE ${CMAKE_CURRENT_LIST_DIR}
     demos/*.c)  
     
file(GLOB_RECURSE _LVGL_SRCS
     RELATIVE ${CMAKE_CURRENT_LIST_DIR}
     lvgl_output/*.c)  

file(GLOB_RECURSE _MENU_SRCS
     RELATIVE ${CMAKE_CURRENT_LIST_DIR}
     menu/*.c)  

file(GLOB_RECURSE _SETTING_SRCS
     RELATIVE ${CMAKE_CURRENT_LIST_DIR}
     setting_lvgl/*.c)  


idf_component_register(SRCS "main.cpp" "lvgl_v8_port.cpp"  ${_DEMOS_SRCS} ${_DRIVER_SRCS} ${_LVGL_SRCS} ${_MENU_SRCS} ${_SETTING_SRCS}
                       PRIV_REQUIRES spi_flash fatfs unity bt nvs_flash esp_wifi spiffs 
                       INCLUDE_DIRS .)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-missing-field-initializers)

# 创建SPIFFS分区镜像，使用pic文件夹作为文件来源
spiffs_create_partition_image(spiffs ${CMAKE_CURRENT_LIST_DIR}/pic FLASH_IN_PROJECT)

# The following code is to avoid the error:
# lvgl_v8_port/managed_components/lvgl__lvgl/demos/stress/lv_demo_stress.c:92:29: error: format '%d' expects argument of
# type 'int', but argument 6 has type 'uint32_t' {aka 'long unsigned int'} [-Werror=format=]

# Get the exact component name
idf_build_get_property(build_components BUILD_COMPONENTS)
foreach(COMPONENT ${build_components})
    if(COMPONENT MATCHES "lvgl" OR COMPONENT MATCHES "lvgl__lvgl")
        set(TARGET_COMPONENT ${COMPONENT})
        break()
    endif()
endforeach()
# Get the component library
if(TARGET_COMPONENT STREQUAL "")
    message(FATAL_ERROR "Component 'lvgl' not found.")
else()
    idf_component_get_property(LVGL_LIB ${TARGET_COMPONENT} COMPONENT_LIB)
endif()
target_compile_options(${LVGL_LIB} PRIVATE "-Wno-format")
set(TARGET_COMPONENT "")



                       
