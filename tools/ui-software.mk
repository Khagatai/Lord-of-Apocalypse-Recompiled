# Private, identity-checked UI backend; no framework source edits.
RT_OBJS := $(filter-out $(BUILD_DIR)/nk_ui_sdlr.o,$(RT_OBJS))
LINK_OBJECTS += $(BUILD_DIR)/loa_ui_sdlr.o
compile: $(BUILD_DIR)/loa_ui_sdlr.o
$(BUILD_DIR)/loa_ui_sdlr.o: $(BUILD_DIR)/ui-runtime/nk_ui_sdlr.c ../../tools/ui_software_fast.h $(RUNTIME_PROFILE_STAMP)
	$(CC) $(CFLAGS) $(RT_NK_UI_FLAGS) -Isrc/ui/backend -I../../tools $(DEPFLAGS) -c $< -o $@
