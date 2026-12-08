# Title-owned host UI extension; upstream sources and revision remain untouched.
-include $(BUILD_DIR)/loa_settings.d $(BUILD_DIR)/loa_host_audio.d $(BUILD_DIR)/loa_input_runtime.d
LINK_OBJECTS += $(BUILD_DIR)/loa_settings.o $(BUILD_DIR)/loa_host_audio.o $(BUILD_DIR)/loa_input_runtime.o
override LDFLAGS += -Wl,--wrap=nk_overlay_frame -Wl,--wrap=nk_overlay_host_open -Wl,--wrap=nk_overlay_host_due -Wl,--wrap=nk_ui_theme_n1 -Wl,--wrap=nk_ui_type -Wl,--wrap=SDL_OpenAudioDevice -Wl,--wrap=SDL_CloseAudioDevice
override LDFLAGS += -Wl,--wrap=nk_overlay_host_draw -Wl,--wrap=nk_ui_scale_for_viewport -Wl,--wrap=nk_ui_set_viewport
override LDFLAGS += -Wl,--wrap=loa_overlay_host_frame
compile: $(BUILD_DIR)/loa_settings.o $(BUILD_DIR)/loa_host_audio.o
compile: $(BUILD_DIR)/loa_input_runtime.o
$(BUILD_DIR)/loa_input_runtime.o: ../../tools/input_runtime.c ../../tools/input_runtime.h $(RUNTIME_PROFILE_STAMP)
	$(CC) $(CFLAGS) $(RT_NK_UI_FLAGS) -I../../tools $(DEPFLAGS) -c $< -o $@
$(BUILD_DIR)/loa_settings.o: ../../tools/in-game-settings.c ../../tools/in-game-menu.h ../../tools/title_settings_menu.h ../../tools/in-game-controls.h ../../tools/controller-settings-contract.h ../../tools/host_audio.h $(RUNTIME_PROFILE_STAMP)
	$(CC) $(CFLAGS) $(RT_NK_UI_FLAGS) $(DEPFLAGS) -c $< -o $@
$(BUILD_DIR)/loa_host_audio.o: ../../tools/host_audio.c ../../tools/host_audio.h $(RUNTIME_PROFILE_STAMP)
	$(CC) $(CFLAGS) $(DEPFLAGS) -c $< -o $@
