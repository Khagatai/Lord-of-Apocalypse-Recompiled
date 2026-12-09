# Identity-checked private GE copy; keep the framework checkout unchanged.
RT_OBJS := $(filter-out $(BUILD_DIR)/ge.o,$(RT_OBJS))
RT_GE_O := $(BUILD_DIR)/loa_ge.o
compile: $(RT_GE_O)
$(RT_GE_O): $(BUILD_DIR)/performance-runtime/ge.c $(RUNTIME_PROFILE_STAMP)
	$(CC) $(GE_CFLAGS) $(DEPFLAGS) -c $< -o $@
