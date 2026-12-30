PICOCALC_MOD_DIR := $(USERMOD_DIR)
SRC_USERMOD_C += $(PICOCALC_MOD_DIR)/modcasioplot.c
# v1.22.0: extmod/modrandom.c di MicroPython v1.24.1 (licenza MIT, non modificato): la porta embed copia solo py/
SRC_USERMOD_C += $(PICOCALC_MOD_DIR)/modrandom.c
# v1.22.0: eval(), exec() e compile() con il controllo dell'UTF-8 (derivati da py/builtinevex.c)
SRC_USERMOD_C += $(PICOCALC_MOD_DIR)/pcevex.c
# v1.34.0: ingresso verso il CAS (scritto per il progetto)
SRC_USERMOD_C += $(PICOCALC_MOD_DIR)/modcas.c
