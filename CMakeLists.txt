if(CONFIG_ZMK_POINTING)
    target_sources(app PRIVATE src/behavior_mouse_speed_toggle.c)
    target_sources(app PRIVATE src/behavior_mouse_speed_move.c)
endif()
