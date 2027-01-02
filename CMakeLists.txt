cmake_minimum_required(VERSION 3.25)
# The version of the program, its file and its installer. A release tag has to match it.
project(PolarPins VERSION 1.0.1 LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# The program has no dependency but Windows and the C++ standard library, and nothing is fetched
# for the build.

# What all the code shares: where its headers are, its definitions and its warnings.
add_library(polarpins_code INTERFACE)
target_include_directories(polarpins_code INTERFACE src)
target_compile_definitions(polarpins_code INTERFACE
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00 WINVER=0x0A00)
target_compile_options(polarpins_code INTERFACE
    $<$<COMPILE_LANGUAGE:CXX>:/W4 /permissive- /utf-8>)
# MSBuild builds only whole projects side by side, and those of the layers wait for each other. With
# /MP the compiler itself takes the files of a project side by side, as Ninja does anyway.
if(CMAKE_GENERATOR MATCHES "Visual Studio")
    target_compile_options(polarpins_code INTERFACE $<$<COMPILE_LANGUAGE:CXX>:/MP>)
endif()

# The above, and the protections of the program file, for every target but the fuzz targets.
add_library(polarpins_build INTERFACE)
target_link_libraries(polarpins_build INTERFACE polarpins_code)
target_compile_options(polarpins_build INTERFACE $<$<COMPILE_LANGUAGE:CXX>:/guard:cf>)
# Windows protects a program as far as its file asks for it: Control Flow Guard, shadow stacks
# for the returns, and the libraries that the program needs from System32 only, never from beside
# it. See decision 0040; tests/smoke/test_program_file.cpp checks them.
target_link_options(polarpins_build INTERFACE /guard:cf /CETCOMPAT)
# Only tools/coverage.ps1 turns this off: the tool that it uses puts a library of its own beside
# the programs and makes them load it.
option(POLARPINS_LIBRARIES_FROM_SYSTEM32
    "The programs load the libraries that they need from System32 only" ON)
if(POLARPINS_LIBRARIES_FROM_SYSTEM32)
    target_link_options(polarpins_build INTERFACE /DEPENDENTLOADFLAG:0x800)
endif()

# Model, geometry and file formats. Must stay free of WinAPI so that it can be unit-tested.
add_library(polarpins_core STATIC
    src/core/blur.cpp
    src/core/blur.hpp
    src/core/color.cpp
    src/core/color.hpp
    src/core/crc32.cpp
    src/core/crc32.hpp
    src/core/crop_model.cpp
    src/core/crop_model.hpp
    src/core/crop_view.cpp
    src/core/crop_view.hpp
    src/core/font_families.cpp
    src/core/font_families.hpp
    src/core/geometry.cpp
    src/core/geometry.hpp
    src/core/help_access.cpp
    src/core/help_access.hpp
    src/core/help_contents.cpp
    src/core/help_contents.hpp
    src/core/help_look.cpp
    src/core/help_look.hpp
    src/core/help_page.cpp
    src/core/help_page.hpp
    src/core/help_reading.cpp
    src/core/help_reading.hpp
    src/core/help_search.cpp
    src/core/help_search.hpp
    src/core/help_text.cpp
    src/core/help_text.hpp
    src/core/help_travel.cpp
    src/core/help_travel.hpp
    src/core/icon_scaling.cpp
    src/core/icon_scaling.hpp
    src/core/inflate.cpp
    src/core/inflate.hpp
    src/core/ini_document.cpp
    src/core/ini_document.hpp
    src/core/language_file.cpp
    src/core/language_file.hpp
    src/core/manager_tiles.cpp
    src/core/manager_tiles.hpp
    src/core/photo.hpp
    src/core/photo_gestures.cpp
    src/core/photo_gestures.hpp
    src/core/photo_layout.cpp
    src/core/photo_layout.hpp
    src/core/photo_list.cpp
    src/core/photo_list.hpp
    src/core/photo_stack.cpp
    src/core/photo_stack.hpp
    src/core/photo_style.cpp
    src/core/photo_style.hpp
    src/core/pixel_buffer.cpp
    src/core/pixel_buffer.hpp
    src/core/placement.cpp
    src/core/placement.hpp
    src/core/profile_backup.cpp
    src/core/profile_backup.hpp
    src/core/profile_format.cpp
    src/core/profile_format.hpp
    src/core/scaling.hpp
    src/core/screen_picture.cpp
    src/core/screen_picture.hpp
    src/core/color_field.cpp
    src/core/color_field.hpp
    src/core/recent_colors.cpp
    src/core/recent_colors.hpp
    src/core/shading.cpp
    src/core/shading.hpp
    src/core/status_columns.cpp
    src/core/status_columns.hpp
    src/core/status_slider.cpp
    src/core/status_slider.hpp
    src/core/touch.cpp
    src/core/touch.hpp
    src/core/ui_text.cpp
    src/core/ui_text.hpp
    src/core/value_slider.cpp
    src/core/value_slider.hpp
    src/core/vector_path.cpp
    src/core/vector_path.hpp
    src/core/welcome.cpp
    src/core/welcome.hpp
    src/core/window_look.cpp
    src/core/window_look.hpp
    src/core/window_order.cpp
    src/core/window_order.hpp
    src/core/window_placement.cpp
    src/core/window_placement.hpp
    src/core/zip_format.cpp
    src/core/zip_format.hpp
)
target_link_libraries(polarpins_core PUBLIC polarpins_build)

# Thin layer over WinAPI.
add_library(polarpins_win STATIC
    src/win/accent_color.cpp
    src/win/accent_color.hpp
    src/win/async_file_writer.cpp
    src/win/async_file_writer.hpp
    src/win/auto_start.cpp
    src/win/auto_start.hpp
    src/win/background_task.cpp
    src/win/background_task.hpp
    src/win/com_object.hpp
    src/win/content.cpp
    src/win/content.hpp
    src/win/dark_mode.cpp
    src/win/dark_mode.hpp
    src/win/desktop.cpp
    src/win/desktop.hpp
    src/win/failure.cpp
    src/win/failure.hpp
    src/win/file_io.cpp
    src/win/file_io.hpp
    src/win/first_picture.cpp
    src/win/first_picture.hpp
    src/win/font_faces.cpp
    src/win/font_faces.hpp
    src/win/handles.cpp
    src/win/handles.hpp
    src/win/layer_bitmap.cpp
    src/win/layer_bitmap.hpp
    src/win/logger.cpp
    src/win/logger.hpp
    src/win/package.cpp
    src/win/package.hpp
    src/win/random_access_file.cpp
    src/win/random_access_file.hpp
    src/win/startup_task.cpp
    src/win/startup_task.hpp
    src/win/taskbar_theme.cpp
    src/win/taskbar_theme.hpp
    src/win/touch.cpp
    src/win/touch.hpp
    src/win/tray_icon.cpp
    src/win/tray_icon.hpp
    src/win/ui_languages.cpp
    src/win/ui_languages.hpp
    src/win/wheel_grab.cpp
    src/win/wheel_grab.hpp
    src/win/window.cpp
    src/win/window.hpp
    src/win/window_icons.cpp
    src/win/window_icons.hpp
)
target_link_libraries(polarpins_win PUBLIC polarpins_core shcore dwrite runtimeobject comctl32
    dwmapi)

add_library(polarpins_render STATIC
    src/render/caption_outline.cpp
    src/render/caption_outline.hpp
    src/render/gdiplus.hpp
    src/render/gdiplus_session.cpp
    src/render/gdiplus_session.hpp
    src/render/handle.cpp
    src/render/handle.hpp
    src/render/help_page_view.cpp
    src/render/help_page_view.hpp
    src/render/help_pictures_ahead.cpp
    src/render/help_pictures_ahead.hpp
    src/render/image_codec.cpp
    src/render/image_codec.hpp
    src/render/photo_renderer.cpp
    src/render/photo_renderer.hpp
    src/render/picture.cpp
    src/render/picture.hpp
    src/render/title_bar.cpp
    src/render/title_bar.hpp
    src/render/welcome_pictures.cpp
    src/render/welcome_pictures.hpp
)
target_link_libraries(polarpins_render PUBLIC polarpins_core polarpins_win gdiplus windowscodecs
    dwrite d2d1)

add_library(polarpins_ui STATIC
    src/ui/clipboard.cpp
    src/ui/clipboard.hpp
    src/ui/color_chooser.cpp
    src/ui/color_chooser.hpp
    src/ui/commands.hpp
    src/ui/confirm_delete_window.cpp
    src/ui/confirm_delete_window.hpp
    src/ui/crop_board.cpp
    src/ui/crop_board.hpp
    src/ui/crop_canvas.cpp
    src/ui/crop_canvas.hpp
    src/ui/dialogs.cpp
    src/ui/dialogs.hpp
    src/ui/help_host.cpp
    src/ui/help_host.hpp
    src/ui/help_pane.cpp
    src/ui/help_pane.hpp
    src/ui/help_pane_access.cpp
    src/ui/help_pane_access.hpp
    src/ui/help_pane_text.cpp
    src/ui/help_pane_text.hpp
    src/ui/help_scenes.cpp
    src/ui/help_scenes.hpp
    src/ui/help_window.cpp
    src/ui/help_window.hpp
    src/ui/menu_picture.cpp
    src/ui/menu_picture.hpp
    src/ui/menus.cpp
    src/ui/menus.hpp
    src/ui/message_window.cpp
    src/ui/message_window.hpp
    src/ui/options_window.cpp
    src/ui/options_window.hpp
    src/ui/photo_desk.cpp
    src/ui/photo_desk.hpp
    src/ui/photo_drag_window.cpp
    src/ui/photo_drag_window.hpp
    src/ui/photo_editors.cpp
    src/ui/photo_editors.hpp
    src/ui/photo_manager.cpp
    src/ui/photo_manager.hpp
    src/ui/photo_window.cpp
    src/ui/photo_window.hpp
    src/ui/progress_window.cpp
    src/ui/progress_window.hpp
    src/ui/properties_window.cpp
    src/ui/properties_window.hpp
    src/ui/shade_wall.cpp
    src/ui/shade_wall.hpp
    src/ui/sounds.cpp
    src/ui/sounds.hpp
    src/ui/strings.cpp
    src/ui/strings.hpp
    src/ui/strings.inc
    src/ui/toolkit/check_box.cpp
    src/ui/toolkit/check_box.hpp
    src/ui/toolkit/chrome.cpp
    src/ui/toolkit/chrome.hpp
    src/ui/toolkit/combo_box.cpp
    src/ui/toolkit/combo_box.hpp
    src/ui/toolkit/dialog_window.cpp
    src/ui/toolkit/dialog_window.hpp
    src/ui/toolkit/edit_box.cpp
    src/ui/toolkit/edit_box.hpp
    src/ui/toolkit/hover.cpp
    src/ui/toolkit/hover.hpp
    src/ui/toolkit/keyboard.cpp
    src/ui/toolkit/keyboard.hpp
    src/ui/toolkit/label.cpp
    src/ui/toolkit/label.hpp
    src/ui/toolkit/menu_bar.cpp
    src/ui/toolkit/menu_bar.hpp
    src/ui/toolkit/push_button.cpp
    src/ui/toolkit/push_button.hpp
    src/ui/toolkit/sdi_window.cpp
    src/ui/toolkit/sdi_window.hpp
    src/ui/toolkit/slider.cpp
    src/ui/toolkit/slider.hpp
    src/ui/toolkit/status_strip.cpp
    src/ui/toolkit/status_strip.hpp
    src/ui/toolkit/tool_button.cpp
    src/ui/toolkit/tool_button.hpp
    src/ui/toolkit/toolbar_icons.cpp
    src/ui/toolkit/toolbar_icons.hpp
    src/ui/toolkit/top_level_window.cpp
    src/ui/toolkit/top_level_window.hpp
    src/ui/window_picture.cpp
    src/ui/window_picture.hpp
    ${CMAKE_CURRENT_BINARY_DIR}/generated/version.hpp
)
target_include_directories(polarpins_ui PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_link_libraries(polarpins_ui PUBLIC polarpins_render comctl32 uxtheme shlwapi
    uiautomationcore)

# The parts of the program below its main window, shared with the integration tests.
add_library(polarpins_app STATIC
    src/app/alerts.cpp
    src/app/alerts.hpp
    src/app/backup_archive.cpp
    src/app/backup_archive.hpp
    src/app/backup_coordinator.cpp
    src/app/backup_coordinator.hpp
    src/app/command_line.cpp
    src/app/command_line.hpp
    src/app/language_catalog.cpp
    src/app/language_catalog.hpp
    src/app/loader_results.cpp
    src/app/loader_results.hpp
    src/app/paint_pace.cpp
    src/app/paint_pace.hpp
    src/app/photo_intake.cpp
    src/app/photo_intake.hpp
    src/app/photo_loader.cpp
    src/app/photo_loader.hpp
    src/app/photo_tasks.cpp
    src/app/photo_tasks.hpp
    src/app/profile.cpp
    src/app/profile.hpp
    src/app/profile_place.cpp
    src/app/profile_place.hpp
    src/app/program_tray_icon.cpp
    src/app/program_tray_icon.hpp
    src/app/startup.cpp
    src/app/startup.hpp
)
target_link_libraries(polarpins_app PUBLIC polarpins_ui)

# The version of the project, for the help, for the file of the program and for its manifest.
configure_file(src/ui/version.hpp.in generated/version.hpp @ONLY)
configure_file(src/app/app.manifest.in generated/app.manifest @ONLY)

add_executable(PolarPins WIN32
    ${CMAKE_CURRENT_BINARY_DIR}/generated/app.manifest
    src/app/app.rc
    src/app/application.cpp
    src/app/application.hpp
    src/app/main.cpp
    src/app/main_window_messages.hpp
    src/app/resource.hpp
    ${CMAKE_CURRENT_BINARY_DIR}/generated/version.hpp
)
target_include_directories(PolarPins PRIVATE resources ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_link_libraries(PolarPins PRIVATE polarpins_app)

# Gives a test program or a tool a note for its icon, one of those in resources/notes, so that
# PolarPins.exe is found at once among them. A resource script of its own has to include note.rc:
# each script numbers the pictures of its icons from 1, and the linker refuses two that do.
function(polarpins_note target note)
    get_target_property(sources ${target} SOURCES)
    if(NOT sources MATCHES "\\.rc(;|$)")
        target_sources(${target} PRIVATE resources/note.rc)
    endif()
    target_include_directories(${target} PRIVATE resources)
    target_compile_definitions(${target} PRIVATE POLARPINS_NOTE="notes/${note}.ico")
endfunction()

# Writes the pictures of the help into files, see tools/make_screenshots.ps1: the program
# draws them itself, and this tool has it draw them all. Not a part of the usual build.
add_executable(polarpins_help_shots EXCLUDE_FROM_ALL
    ${CMAKE_CURRENT_BINARY_DIR}/generated/app.manifest
    src/app/resource.hpp
    tools/help_shots/help_shots.rc
    tools/help_shots/main.cpp
)
target_include_directories(polarpins_help_shots PRIVATE
    resources ${CMAKE_CURRENT_BINARY_DIR}/generated)
target_link_libraries(polarpins_help_shots PRIVATE polarpins_app)
polarpins_note(polarpins_help_shots help-shots)

# Keeps a Remote Desktop session at a display scale of its own, so that the help pictures can be
# made in Windows Sandbox at the scale of the help, and closes and opens the connection, so that
# the tests can run there while nobody is connected. Not a part of the usual build.
add_executable(polarpins_sandbox_session EXCLUDE_FROM_ALL tools/sandbox_session/main.cpp)
target_link_libraries(polarpins_sandbox_session PRIVATE polarpins_build dwmapi ole32 oleaut32)
polarpins_note(polarpins_sandbox_session sandbox-session)

# Draws the frames of the toolbar icons from their drawings, see tools/draw_toolbar_icons.py.
# It needs none of the frames, and it is small, so it is a part of the usual build: a change
# that breaks it is noticed, and the script finds it built.
add_executable(polarpins_icon_frames tools/icon_frames/main.cpp)
target_link_libraries(polarpins_icon_frames PRIVATE polarpins_render)
polarpins_note(polarpins_icon_frames icon-frames)

# The probes: each tries one thing which no test can, when its question comes up again, and
# tools/probe_in_sandbox.ps1 runs it in Windows Sandbox. Not a part of the usual build, and
# SonarQube Cloud does not analyze their C++: see docs/decisions/0126. polarpins_probes is all of
# them, and CI builds it, so that a probe goes on compiling without warnings. A new probe is one
# more line of the list: its target has the name of its folder, polarpins_probe_touch and so on.
add_custom_target(polarpins_probes)
foreach(source IN ITEMS
    tools/probes/help_leak/main.cpp
    tools/probes/help_scroll/main.cpp
    tools/probes/help_speed/main.cpp
    tools/probes/opening_frame/main.cpp
    tools/probes/opening_paint/main.cpp
    tools/probes/taskbar_icon/main.cpp
    tools/probes/touch/main.cpp
)
    cmake_path(GET source PARENT_PATH folder)
    cmake_path(GET folder FILENAME name)
    # probe_session.hpp keeps a probe from doing anything outside the session of the tool.
    add_executable(polarpins_probe_${name} EXCLUDE_FROM_ALL
        ${source} tools/probes/probe_session.hpp)
    target_include_directories(polarpins_probe_${name} PRIVATE tools/probes)
    target_link_libraries(polarpins_probe_${name} PRIVATE polarpins_build)
    polarpins_note(polarpins_probe_${name} probes)
    add_dependencies(polarpins_probes polarpins_probe_${name})
endforeach()
# The touches: without a console, whose window would lie over the photos.
set_target_properties(polarpins_probe_touch PROPERTIES WIN32_EXECUTABLE ON)
target_link_options(polarpins_probe_touch PRIVATE /ENTRY:wmainCRTStartup)
target_link_libraries(polarpins_probe_touch PRIVATE winmm)
# A window that opens: they record the screen, on which a console would be seen as well.
foreach(name IN ITEMS opening_frame opening_paint)
    target_sources(polarpins_probe_${name} PRIVATE tools/probes/opening.hpp)
    set_target_properties(polarpins_probe_${name} PROPERTIES WIN32_EXECUTABLE ON)
    target_link_options(polarpins_probe_${name} PRIVATE /ENTRY:wmainCRTStartup)
    target_link_libraries(polarpins_probe_${name} PRIVATE d3d11 dwmapi dxgi gdiplus)
endforeach()
# The button on the taskbar: the probe has a DLL, which it has Windows put into the program that
# it has started, with a hook for the thread of its windows. There it notes the messages of a
# window that opens, and holds the thread up on request. Nobody else loads it.
add_library(polarpins_probe_taskbar_icon_hook MODULE EXCLUDE_FROM_ALL
    tools/probes/taskbar_icon/hook.cpp tools/probes/taskbar_icon/shared.hpp)
target_link_libraries(polarpins_probe_taskbar_icon_hook PRIVATE polarpins_build)
add_dependencies(polarpins_probe_taskbar_icon polarpins_probe_taskbar_icon_hook)
target_sources(polarpins_probe_taskbar_icon PRIVATE
    tools/probes/opening.hpp tools/probes/taskbar_icon/shared.hpp)
set_target_properties(polarpins_probe_taskbar_icon PROPERTIES WIN32_EXECUTABLE ON)
target_link_options(polarpins_probe_taskbar_icon PRIVATE /ENTRY:wmainCRTStartup)
target_link_libraries(polarpins_probe_taskbar_icon PRIVATE dbghelp dwmapi gdiplus)

enable_testing()
# The tests themselves are not optimized, also in Release: that took the compiler as long as the
# whole program. What they test is optimized, since the libraries and the program are built as
# ever. With Ninja the compiler would warn that /Od takes the place of /O2.
add_library(polarpins_test_code INTERFACE)
if(CMAKE_GENERATOR MATCHES "Visual Studio")
    target_compile_options(polarpins_test_code INTERFACE $<$<COMPILE_LANGUAGE:CXX>:/Od>)
endif()

add_executable(polarpins_tests
    tests/test_framework.hpp
    tests/unit/packed_data.hpp
    tests/unit/test_blur.cpp
    tests/unit/test_color.cpp
    tests/unit/test_color_field.cpp
    tests/unit/test_crc32.cpp
    tests/unit/test_crop_model.cpp
    tests/unit/test_crop_view.cpp
    tests/unit/test_font_families.cpp
    tests/unit/test_geometry.cpp
    tests/unit/test_help_access.cpp
    tests/unit/test_help_contents.cpp
    tests/unit/test_help_look.cpp
    tests/unit/test_help_page.cpp
    tests/unit/test_help_reading.cpp
    tests/unit/test_help_search.cpp
    tests/unit/test_help_text.cpp
    tests/unit/test_help_travel.cpp
    tests/unit/test_icon_scaling.cpp
    tests/unit/test_inflate.cpp
    tests/unit/test_ini_document.cpp
    tests/unit/test_language_file.cpp
    tests/unit/test_manager_tiles.cpp
    tests/unit/test_photo.cpp
    tests/unit/test_photo_gestures.cpp
    tests/unit/test_photo_layout.cpp
    tests/unit/test_photo_list.cpp
    tests/unit/test_photo_stack.cpp
    tests/unit/test_photo_style.cpp
    tests/unit/test_pixel_buffer.cpp
    tests/unit/test_placement.cpp
    tests/unit/test_profile_backup.cpp
    tests/unit/test_profile_format.cpp
    tests/unit/test_recent_colors.cpp
    tests/unit/test_scaling.cpp
    tests/unit/test_screen_picture.cpp
    tests/unit/test_shading.cpp
    tests/unit/test_status_columns.cpp
    tests/unit/test_status_slider.cpp
    tests/unit/test_touch.cpp
    tests/unit/test_ui_text.cpp
    tests/unit/test_value_slider.cpp
    tests/unit/test_vector_path.cpp
    tests/unit/test_welcome.cpp
    tests/unit/test_window_look.cpp
    tests/unit/test_window_order.cpp
    tests/unit/test_window_placement.cpp
    tests/unit/test_zip_format.cpp
    tests/unit/time_by_length.hpp
    tests/unit/unit_main.cpp
)
target_include_directories(polarpins_tests PRIVATE tests)
target_link_libraries(polarpins_tests PRIVATE polarpins_core polarpins_test_code)
polarpins_note(polarpins_tests unit-tests)
add_test(NAME polarpins_tests COMMAND polarpins_tests)
# Some of them compare how long something takes. The other two programs run side by side.
set_tests_properties(polarpins_tests PROPERTIES RUN_SERIAL TRUE)

# Runs the WinAPI, GDI+ and WIC layers for real, in temporary folders and
# without showing a window. Same manifest and built-in files as the program.
add_executable(polarpins_integration_tests
    ${CMAKE_CURRENT_BINARY_DIR}/generated/app.manifest
    tests/integration/built_in_files.hpp
    tests/integration/contrast_theme.hpp
    tests/integration/dark_palette.hpp
    tests/integration/disk_calls.cpp
    tests/integration/disk_calls.hpp
    tests/integration/draw_text_calls.hpp
    tests/integration/during_the_wait.hpp
    tests/integration/failing_program.hpp
    tests/integration/frame_drawing.hpp
    tests/integration/help_checks.hpp
    tests/integration/hidden_program.hpp
    tests/integration/icon_checks.hpp
    tests/integration/import_table.hpp
    tests/integration/integration_main.cpp
    tests/integration/menu_letters.hpp
    tests/integration/muted_beeps.hpp
    tests/integration/notification_area.hpp
    tests/integration/order_moves.hpp
    tests/integration/pixel_reads.hpp
    tests/integration/pointer_place.hpp
    tests/integration/refused_memory.cpp
    tests/integration/refused_memory.hpp
    tests/integration/scratch_folder.hpp
    tests/integration/screen_checks.hpp
    tests/integration/stand_in_desktop.hpp
    tests/integration/stand_in_displays.hpp
    tests/integration/stand_in_startup_task.hpp
    tests/integration/stray_frame_line.hpp
    tests/integration/test_accent.cpp
    tests/integration/test_alerts.cpp
    tests/integration/test_async_file_writer.cpp
    tests/integration/test_auto_start.cpp
    tests/integration/test_background_task.cpp
    tests/integration/test_backup_archive.cpp
    tests/integration/test_backup_coordinator.cpp
    tests/integration/test_clipboard.cpp
    tests/integration/test_color_chooser.cpp
    tests/integration/test_command_line.cpp
    tests/integration/test_content.cpp
    tests/integration/test_crop_board.cpp
    tests/integration/test_desktop.cpp
    tests/integration/test_dialog_controls.cpp
    tests/integration/test_file_io.cpp
    tests/integration/test_font_faces.cpp
    tests/integration/test_handle.cpp
    tests/integration/test_help_host.cpp
    tests/integration/test_help_page_view.cpp
    tests/integration/test_help_pages.cpp
    tests/integration/test_help_pane.cpp
    tests/integration/test_help_pane_access.cpp
    tests/integration/test_help_pictures_ahead.cpp
    tests/integration/test_help_scenes.cpp
    tests/integration/test_help_window.cpp
    tests/integration/test_icons.cpp
    tests/integration/test_image_codec.cpp
    tests/integration/test_language_catalog.cpp
    tests/integration/test_languages.cpp
    tests/integration/test_layer_bitmap.cpp
    tests/integration/test_loader_results.cpp
    tests/integration/test_logger.cpp
    tests/integration/test_message_windows.cpp
    tests/integration/test_open_dialog.cpp
    tests/integration/test_opening_windows.cpp
    tests/integration/test_options_window.cpp
    tests/integration/test_paint_pace.cpp
    tests/integration/test_photo_desk.cpp
    tests/integration/test_photo_drag_window.cpp
    tests/integration/test_photo_editors.cpp
    tests/integration/test_photo_intake.cpp
    tests/integration/test_photo_loader.cpp
    tests/integration/test_photo_manager.cpp
    tests/integration/test_photo_tasks.cpp
    tests/integration/test_photo_window.cpp
    tests/integration/test_picture.cpp
    tests/integration/test_pictures.hpp
    tests/integration/test_profile_folder.cpp
    tests/integration/test_profile_place.cpp
    tests/integration/test_program_tray_icon.cpp
    tests/integration/test_progress_window.cpp
    tests/integration/test_properties_window.cpp
    tests/integration/test_random_access_file.cpp
    tests/integration/test_renderer.cpp
    tests/integration/test_scratch_folder.cpp
    tests/integration/test_screen_checks.cpp
    tests/integration/test_shade_wall.cpp
    tests/integration/test_sounds.cpp
    tests/integration/test_startup.cpp
    tests/integration/test_status_strip.cpp
    tests/integration/test_taskbar_theme.cpp
    tests/integration/test_resources.rc
    tests/integration/test_top_level_window.cpp
    tests/integration/test_tray_icon.cpp
    tests/integration/test_welcome_pictures.cpp
    tests/integration/test_wheel_grab.cpp
    tests/integration/test_window.cpp
    tests/integration/test_window_icons.cpp
    tests/integration/text_room.hpp
    tests/integration/vast_picture.hpp
    tests/test_framework.hpp
)
target_include_directories(polarpins_integration_tests PRIVATE resources tests)
# Only the tests ask Windows whether anybody is connected to their session (wtsapi32): the
# program knows a disconnected session by its monitor.
target_link_libraries(polarpins_integration_tests PRIVATE polarpins_app polarpins_test_code
    wtsapi32)
polarpins_note(polarpins_integration_tests integration-tests)
add_test(NAME polarpins_integration_tests COMMAND polarpins_integration_tests)

# Starts copies of the program itself with temporary profiles, each on a hidden
# desktop of its own. Skipped while Polar Pins runs in the session.
add_executable(polarpins_smoke_tests
    tests/smoke/account_folder.hpp
    tests/smoke/program_under_test.hpp
    tests/smoke/smoke_helpers.hpp
    tests/smoke/smoke_main.cpp
    tests/smoke/test_backup_smoke.cpp
    tests/smoke/test_help.cpp
    tests/smoke/test_portable_copy.cpp
    tests/smoke/test_profile_errors.cpp
    tests/smoke/test_program_file.cpp
    tests/smoke/test_program_icons.cpp
    tests/smoke/test_startup.cpp
    tests/test_framework.hpp
)
target_include_directories(polarpins_smoke_tests PRIVATE tests tests/integration)
target_compile_definitions(polarpins_smoke_tests PRIVATE
    POLARPINS_LIBRARIES_FROM_SYSTEM32=$<BOOL:${POLARPINS_LIBRARIES_FROM_SYSTEM32}>)
# version: a test asks Windows for the version of the program file.
target_link_libraries(polarpins_smoke_tests PRIVATE polarpins_render polarpins_test_code version uiautomationcore)
polarpins_note(polarpins_smoke_tests smoke-tests)
add_dependencies(polarpins_smoke_tests PolarPins)
add_test(NAME polarpins_smoke_tests COMMAND polarpins_smoke_tests $<TARGET_FILE:PolarPins>)
set_tests_properties(polarpins_smoke_tests PROPERTIES SKIP_RETURN_CODE 77)

# Only tools/coverage.ps1 turns this on. It saves about half of the time of that build, but a file
# that lacks an #include then compiles all the same: the usual build has to notice that.
option(POLARPINS_PRECOMPILED_HEADERS "Compile the headers that most files need once" OFF)
if(POLARPINS_PRECOMPILED_HEADERS)
    set(polarpins_std_headers <algorithm> <array> <chrono> <cmath> <cstdint> <filesystem> <format>
        <functional> <map> <memory> <optional> <span> <string> <string_view> <unordered_map>
        <vector>)
    foreach(target IN ITEMS polarpins_core polarpins_tests)
        target_precompile_headers(${target} PRIVATE ${polarpins_std_headers})
    endforeach()
    foreach(target IN ITEMS polarpins_win polarpins_render polarpins_ui polarpins_app PolarPins
            polarpins_integration_tests polarpins_smoke_tests)
        target_precompile_headers(${target} PRIVATE <windows.h> ${polarpins_std_headers})
    endforeach()
endif()

# Fuzz targets: libFuzzer feeds them made-up inputs for the code that reads what comes from
# elsewhere, backups and language files, and AddressSanitizer stops at the first wrong access to
# memory. Both come with MSVC. tools/fuzz.ps1 builds them in Release and runs them; they are not a
# part of the usual build. The code they reach is compiled again with both, and without the
# protections of polarpins_build: those would keep the programs from loading the library of
# AddressSanitizer, which is copied beside them.
get_target_property(polarpins_core_sources polarpins_core SOURCES)
add_library(polarpins_fuzzed STATIC EXCLUDE_FROM_ALL
    ${polarpins_core_sources}
    src/win/file_io.cpp
    src/win/file_io.hpp
    src/win/handles.cpp
    src/win/handles.hpp
    tests/fuzz/fuzz_support.hpp
)
target_link_libraries(polarpins_fuzzed PUBLIC polarpins_code)
target_compile_options(polarpins_fuzzed PUBLIC /Zi /fsanitize=address /fsanitize=fuzzer)
target_link_options(polarpins_fuzzed PUBLIC /DEBUG)
# SonarQube Cloud analyzes the code as the program is built, once.
set_target_properties(polarpins_fuzzed PROPERTIES EXPORT_COMPILE_COMMANDS OFF)
cmake_path(GET CMAKE_CXX_COMPILER PARENT_PATH polarpins_compiler_folder)
# Each file is a target of its own, polarpins_fuzz_inflate and so on.
foreach(source IN ITEMS
    tests/fuzz/fuzz_inflate.cpp
    tests/fuzz/fuzz_language.cpp
    tests/fuzz/fuzz_profile.cpp
    tests/fuzz/fuzz_zip.cpp
    tests/fuzz/fuzz_zip_writer.cpp
)
    cmake_path(GET source STEM name)
    add_executable(polarpins_${name} EXCLUDE_FROM_ALL ${source})
    target_link_libraries(polarpins_${name} PRIVATE polarpins_fuzzed)
    polarpins_note(polarpins_${name} fuzz-targets)
    set_target_properties(polarpins_${name} PROPERTIES EXPORT_COMPILE_COMMANDS OFF)
    add_custom_command(TARGET polarpins_${name} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${polarpins_compiler_folder}/clang_rt.asan_dynamic-x86_64.dll"
            "$<TARGET_FILE_DIR:polarpins_${name}>")
endforeach()
