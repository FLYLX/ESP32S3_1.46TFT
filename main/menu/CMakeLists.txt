SET(SOURCES screens/ui_Screen1.c
    screens/ui_Screen2.c
    menu_ui.c
    components/menu_ui_comp_hook.c
    ui_helpers.c
    images/ui_img_customerservicetwotone_png.c
    images/ui_img_clockcircletwotone_png.c
    images/ui_img_73772136.c
    images/ui_img_478665424.c
    images/ui_img_840545791.c)

add_library(ui ${SOURCES})
