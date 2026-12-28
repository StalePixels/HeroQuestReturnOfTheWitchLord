# banks.mk: written by sp.py. Do not edit it by hand; run sp.py to change it.

# The bank rules use the file list code of the Makefile that sp.py new writes.
ifndef sp_lst_srcs
$(error banks.mk needs the Makefile of framework 0.2.0 or later. Run tools/sp_upgrade.py of the framework in this folder)
endif

SP_TYPE := nex
SP_LIB := lib/gitinit2gameshit
SP_BANK_NAMES := rules
SP_BANK_rules := 12
SP_PAGE_NAMES := boot disk view ui menu snd art sight wall
SP_PAGE_boot := 40
SP_PAGE_disk := 41
SP_PAGE_view := 31
SP_PAGE_ui := 43
SP_PAGE_menu := 44
SP_PAGE_snd := 45
SP_PAGE_art := 46
SP_PAGE_sight := 47
SP_PAGE_wall := 91

# Each page is linked at 0xC000, where sp_far8 runs it.
SP_PRAGMAS := -pragma-define:CRT_ORG_BANK_15_H=0xC000 -pragma-define:CRT_ORG_BANK_20_L=0xC000 -pragma-define:CRT_ORG_BANK_20_H=0xC000 -pragma-define:CRT_ORG_BANK_21_H=0xC000 -pragma-define:CRT_ORG_BANK_22_L=0xC000 -pragma-define:CRT_ORG_BANK_22_H=0xC000 -pragma-define:CRT_ORG_BANK_23_L=0xC000 -pragma-define:CRT_ORG_BANK_23_H=0xC000 -pragma-define:CRT_ORG_BANK_45_H=0xC000

# Output settings for the bank rules; the Makefile sets them (make V=1 prints full commands).
Q ?= @
SAY ?= @echo

# Data files placed by sp.py asset add: a change to one compiles its list again.
SP_ASSETS_main := 
SP_ASSETS_rules := 
SP_ASSETS_boot := 
SP_ASSETS_disk := 
SP_ASSETS_view := 
SP_ASSETS_ui := 
SP_ASSETS_menu := 
SP_ASSETS_snd := 
SP_ASSETS_art := data/floor.bin
SP_ASSETS_sight := 
SP_ASSETS_wall := data/wall.bin

# A bank is compiled only when its list has a file that main memory does not.
# SP_SRCS_NAME is set in the Makefile, after it includes banks.mk.
SP_BANK_OBJS =

# Bank rules: 16K bank 12, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_rules)),$(TMP_DIR)/bank_rules.o)
$(TMP_DIR)/bank_rules.o: $(call sp_lst_files,src/rules/rules.lst) $(SP_ASSETS_rules) $(DEPS) | dirs
	$(SAY) "  CC    bank rules (src/rules/rules.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_12 --constsegBANK_12 \
		--datasegBANK_12 --bsssegBANK_12 \
		$(SP_SRCS_rules) -o$@

# Page boot: 8K page 40 (first half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_boot)),$(TMP_DIR)/page_boot.o)
$(TMP_DIR)/page_boot.o: $(call sp_lst_files,src/boot/boot.lst) $(SP_ASSETS_boot) $(DEPS) | dirs
	$(SAY) "  CC    page boot (src/boot/boot.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_L --constsegBANK_20_L \
		--datasegBANK_20_L --bsssegBANK_20_L \
		$(SP_SRCS_boot) -o$@

# Page disk: 8K page 41 (second half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_disk)),$(TMP_DIR)/page_disk.o)
$(TMP_DIR)/page_disk.o: $(call sp_lst_files,src/disk/disk.lst) $(SP_ASSETS_disk) $(DEPS) | dirs
	$(SAY) "  CC    page disk (src/disk/disk.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_H --constsegBANK_20_H \
		--datasegBANK_20_H --bsssegBANK_20_H \
		$(SP_SRCS_disk) -o$@

# Page view: 8K page 31 (second half of 16K bank 15), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_view)),$(TMP_DIR)/page_view.o)
$(TMP_DIR)/page_view.o: $(call sp_lst_files,src/view/view.lst) $(SP_ASSETS_view) $(DEPS) | dirs
	$(SAY) "  CC    page view (src/view/view.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_15_H --constsegBANK_15_H \
		--datasegBANK_15_H --bsssegBANK_15_H \
		$(SP_SRCS_view) -o$@

# Page ui: 8K page 43 (second half of 16K bank 21), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_ui)),$(TMP_DIR)/page_ui.o)
$(TMP_DIR)/page_ui.o: $(call sp_lst_files,src/ui/ui.lst) $(SP_ASSETS_ui) $(DEPS) | dirs
	$(SAY) "  CC    page ui (src/ui/ui.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_21_H --constsegBANK_21_H \
		--datasegBANK_21_H --bsssegBANK_21_H \
		$(SP_SRCS_ui) -o$@

# Page menu: 8K page 44 (first half of 16K bank 22), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_menu)),$(TMP_DIR)/page_menu.o)
$(TMP_DIR)/page_menu.o: $(call sp_lst_files,src/menu/menu.lst) $(SP_ASSETS_menu) $(DEPS) | dirs
	$(SAY) "  CC    page menu (src/menu/menu.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_22_L --constsegBANK_22_L \
		--datasegBANK_22_L --bsssegBANK_22_L \
		$(SP_SRCS_menu) -o$@

# Page snd: 8K page 45 (second half of 16K bank 22), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_snd)),$(TMP_DIR)/page_snd.o)
$(TMP_DIR)/page_snd.o: $(call sp_lst_files,src/snd/snd.lst) $(SP_ASSETS_snd) $(DEPS) | dirs
	$(SAY) "  CC    page snd (src/snd/snd.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_22_H --constsegBANK_22_H \
		--datasegBANK_22_H --bsssegBANK_22_H \
		$(SP_SRCS_snd) -o$@

# Page art: 8K page 46 (first half of 16K bank 23), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_art)),$(TMP_DIR)/page_art.o)
$(TMP_DIR)/page_art.o: $(call sp_lst_files,src/art/art.lst) $(SP_ASSETS_art) $(DEPS) | dirs
	$(SAY) "  CC    page art (src/art/art.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_23_L --constsegBANK_23_L \
		--datasegBANK_23_L --bsssegBANK_23_L \
		$(SP_SRCS_art) -o$@

# Page sight: 8K page 47 (second half of 16K bank 23), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_sight)),$(TMP_DIR)/page_sight.o)
$(TMP_DIR)/page_sight.o: $(call sp_lst_files,src/sight/sight.lst) $(SP_ASSETS_sight) $(DEPS) | dirs
	$(SAY) "  CC    page sight (src/sight/sight.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_23_H --constsegBANK_23_H \
		--datasegBANK_23_H --bsssegBANK_23_H \
		$(SP_SRCS_sight) -o$@

# Page wall: 8K page 91 (second half of 16K bank 45), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_wall)),$(TMP_DIR)/page_wall.o)
$(TMP_DIR)/page_wall.o: $(call sp_lst_files,src/wall/wall.lst) $(SP_ASSETS_wall) $(DEPS) | dirs
	$(SAY) "  CC    page wall (src/wall/wall.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_45_H --constsegBANK_45_H \
		--datasegBANK_45_H --bsssegBANK_45_H \
		$(SP_SRCS_wall) -o$@
