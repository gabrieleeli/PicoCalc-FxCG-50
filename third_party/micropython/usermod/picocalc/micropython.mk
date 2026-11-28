PICOCALC_MOD_DIR := $(USERMOD_DIR)
SRC_USERMOD_C += $(PICOCALC_MOD_DIR)/modcasioplot.c
# v1.22.0: extmod/modrandom.c di MicroPython v1.24.1 (licenza MIT, non modificato): la porta embed copia solo py/
SRC_USERMOD_C += $(PICOCALC_MOD_DIR)/modrandom.c
