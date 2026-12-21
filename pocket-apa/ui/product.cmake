# Start the product view after Muse has built its native LVGL screen.
function(pocket_add_face target caller)
    set_property(SOURCE "${caller}" TARGET_DIRECTORY ${target}
        APPEND PROPERTY COMPILE_DEFINITIONS muse_ui_start=pocket_ui_start)
    target_sources(${target} PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/pocket_home.c")
    target_include_directories(${target} PRIVATE
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../firmware/components/pocket_provider/include")
endfunction()
