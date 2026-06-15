# Get the directory of the current module, using the standard variable
FASTRSA_MOD_DIR := $(USERMOD_DIR)

# Add our source file to the build using the standard SRC_USERMOD variable
SRC_USERMOD += $(FASTRSA_MOD_DIR)/fastrsa.c