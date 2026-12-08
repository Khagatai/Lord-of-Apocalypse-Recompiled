# Title-owned disconnect policy and nonmodal Vulkan notice; no upstream edits.
-include $(BUILD_DIR)/loa_controller_notice.d $(BUILD_DIR)/loa_controller_notice_ui.d $(BUILD_DIR)/loa_notice_renderer.d
LINK_OBJECTS += $(BUILD_DIR)/loa_controller_notice.o $(BUILD_DIR)/loa_controller_notice_ui.o $(BUILD_DIR)/loa_notice_renderer.o
override LDFLAGS += -Wl,--wrap=sdl3vk_init -Wl,--wrap=sdl3vk_shutdown -Wl,--wrap=sdl3vk_poll -Wl,--wrap=sdl3vk_take_pause_request -Wl,--wrap=sdl3vk_set_ui_pass
compile: $(BUILD_DIR)/loa_controller_notice.o $(BUILD_DIR)/loa_controller_notice_ui.o $(BUILD_DIR)/loa_notice_renderer.o
$(BUILD_DIR)/loa_controller_notice.o: ../../tools/controller_notice.c ../../tools/controller_notice_state.h ../../tools/controller_notice_ui.h $(RUNTIME_PROFILE_STAMP)
	$(CC) $(CFLAGS) $(RT_NK_UI_FLAGS) -Isrc/rt/gpu_sdl3vk $(DEPFLAGS) -c $< -o $@
$(BUILD_DIR)/loa_controller_notice_ui.o: ../../tools/controller_notice_ui.c ../../tools/controller_notice_ui.h $(RUNTIME_PROFILE_STAMP)
	$(CC) $(CFLAGS) $(RT_NK_UI_FLAGS) -Isrc/rt/gpu_sdl3vk $(DEPFLAGS) -c $< -o $@
$(BUILD_DIR)/loa_notice_renderer.o: $(BUILD_DIR)/controller-runtime/notice_ui.c $(RUNTIME_PROFILE_STAMP)
	$(CC) $(CFLAGS) $(RT_NK_UI_FLAGS) -Isrc/rt/gpu_sdl3vk $(DEPFLAGS) -c $< -o $@
