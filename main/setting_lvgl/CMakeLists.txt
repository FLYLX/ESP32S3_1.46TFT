SET(SOURCES screens/ui_Screen1.c
    setting_ui.c
    components/setting_ui_comp_hook.c
    ui_helpers.c)

add_library(ui ${SOURCES})
