FASTRSA_MOD_DIR := $(USERMOD_DIR)
# Add all C files to SRC_USERMOD.
SRC_USERMOD += $(FASTRSA_MOD_DIR)/fastrsa.c

# We can add our module folder to include paths if needed
# This is not actually needed in this example.
#CFLAGS_USERMOD += -I$(FASTRSA_MOD_DIR)
#SRC_USER_C_MODULE += $(FASTRSA_MOD_DIR)/fastrsa.c
