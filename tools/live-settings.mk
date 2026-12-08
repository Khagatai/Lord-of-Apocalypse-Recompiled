# Private presentation/GUI seams; upstream stays pinned.
-include $(BUILD_DIR)/loa_live_gui.d $(BUILD_DIR)/loa_live_present.d $(BUILD_DIR)/loa_live_overlay_host.d
RT_OBJS := $(filter-out $(BUILD_DIR)/gui.o $(BUILD_DIR)/sdl3vk.o $(BUILD_DIR)/overlay_host.o,$(RT_OBJS))
LINK_OBJECTS += $(BUILD_DIR)/loa_live_gui.o $(BUILD_DIR)/loa_live_present.o $(BUILD_DIR)/loa_live_overlay_host.o
compile: $(BUILD_DIR)/loa_live_gui.o $(BUILD_DIR)/loa_live_present.o $(BUILD_DIR)/loa_live_overlay_host.o
$(BUILD_DIR)/loa_live_overlay_host.o: $(BUILD_DIR)/live-runtime/overlay_host.c $(RUNTIME_PROFILE_STAMP)
	$(CC) $(CFLAGS) $(RT_NK_UI_FLAGS) -Isrc/rt/overlay -I../../tools $(DEPFLAGS) -c $< -o $@
$(BUILD_DIR)/loa_live_gui.o: $(BUILD_DIR)/live-runtime/gui.c ../../tools/live_upscale.h $(RUNTIME_PROFILE_STAMP)
	$(CC) $(CFLAGS) $(RT_NK_UI_FLAGS) -Isrc/rt/gpu_sdl3vk -I../../tools $(DEPFLAGS) -c $< -o $@
$(BUILD_DIR)/loa_live_present.o: $(BUILD_DIR)/live-runtime/sdl3vk.c ../../tools/live_present.h $(RUNTIME_PROFILE_STAMP)
	$(CC) $(CFLAGS) $(RT_NK_UI_FLAGS) -Isrc/rt/gpu_sdl3vk -I../../tools $(DEPFLAGS) -c $< -o $@
