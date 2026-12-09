# Title-owned, identity-checked private renderer copy; upstream stays pinned.
RT_OBJS := $(filter-out $(BUILD_DIR)/ge_gpu.o $(BUILD_DIR)/texrepl.o,$(RT_OBJS))
LOA_MINIZ_DIR := third_party/libchdr/deps/miniz-3.1.2
LOA_MINIZ_FLAGS := -DMINIZ_NO_ARCHIVE_APIS -DMINIZ_NO_DEFLATE_APIS -DMINIZ_NO_ZLIB_APIS -DMINIZ_NO_STDIO
LINK_OBJECTS += $(BUILD_DIR)/loa_ge_gpu.o $(BUILD_DIR)/loa_texrepl.o $(BUILD_DIR)/loa_png_inflate.o
compile: $(BUILD_DIR)/loa_ge_gpu.o $(BUILD_DIR)/loa_texrepl.o $(BUILD_DIR)/loa_png_inflate.o
$(BUILD_DIR)/loa_png_inflate.o: $(LOA_MINIZ_DIR)/miniz.c $(LOA_MINIZ_DIR)/miniz.h
	$(CC) $(CFLAGS) $(LOA_MINIZ_FLAGS) $(DEPFLAGS) -c $< -o $@
$(BUILD_DIR)/loa_texrepl.o: $(BUILD_DIR)/hd-renderer/texrepl.c
	$(CC) $(CFLAGS) $(LOA_MINIZ_FLAGS) -I$(LOA_MINIZ_DIR) $(DEPFLAGS) -c $< -o $@
$(BUILD_DIR)/loa_ge_gpu.o: $(BUILD_DIR)/hd-renderer/ge_gpu.c $(BUILD_DIR)/hd-renderer/mip_gpu.c $(BUILD_DIR)/hd-renderer/mip_chain.c $(BUILD_DIR)/hd-renderer/sampler_pack.c $(BUILD_DIR)/hd-renderer/texture_lookup.h $(BUILD_DIR)/hd-renderer/transfer_targets.h $(BUILD_DIR)/hd-renderer/texture_transitions.h
	$(CC) $(CFLAGS) -Isrc/rt/gpu_sdl3vk -I../../tools $(DEPFLAGS) -c $< -o $@
