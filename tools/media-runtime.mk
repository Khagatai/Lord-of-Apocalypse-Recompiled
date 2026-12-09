# Identity-checked private source copy; original framework checkout stays pinned.
RT_OBJS := $(filter-out $(BUILD_DIR)/mpeg.o $(BUILD_DIR)/hle_audio.o $(BUILD_DIR)/hle_mpeg.o $(BUILD_DIR)/psmf_producer.o,$(RT_OBJS))
LOA_MEDIA_OBJECTS := $(addprefix $(BUILD_DIR)/,loa_mpeg.o loa_audio.o loa_hle_mpeg.o loa_psmf_producer.o loa_movie_subtitles.o)
LINK_OBJECTS += $(LOA_MEDIA_OBJECTS)
compile: $(LOA_MEDIA_OBJECTS)
$(BUILD_DIR)/loa_hle_mpeg.o: $(BUILD_DIR)/media-runtime/hle_mpeg.c
	$(CC) $(CFLAGS) $(HLE_INCLUDES) $(DEPFLAGS) -c $< -o $@
$(BUILD_DIR)/loa_psmf_producer.o: $(BUILD_DIR)/media-runtime/psmf_producer.c
	$(CC) $(CFLAGS) $(DEPFLAGS) -c $< -o $@
$(BUILD_DIR)/loa_mpeg.o: $(BUILD_DIR)/media-runtime/mpeg.c
	$(CC) $(CFLAGS) $(DEPFLAGS) -c $< -o $@
$(BUILD_DIR)/loa_audio.o: $(BUILD_DIR)/media-runtime/hle_audio.c ../../tools/audio_diagnostics.h
	$(CC) $(CFLAGS) $(HLE_INCLUDES) -I../../tools $(DEPFLAGS) -c $< -o $@
$(BUILD_DIR)/loa_movie_subtitles.o: ../../tools/movie_subtitles.c ../../tools/movie_caption_format.h
	$(CC) $(CFLAGS) $(DEPFLAGS) -c $< -o $@
