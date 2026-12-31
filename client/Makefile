ifeq ($(strip $(DEVKITPPC)),)
$(error "DEVKITPPC non defini")
endif

include $(DEVKITPPC)/wii_rules

TARGET  := boot
DIST    := dist
BUILD   := build
SOURCES := src
INCLUDES  := $(BUILD) $(SOURCES) $(DEVKITPRO)/portlibs/wii/include $(DEVKITPPC)/powerpc-eabi/include/ $(DEVKITPRO)/libogc/include/ $(DEVKITPRO)/portlibs/ppc/include

LIBDIRS := $(DEVKITPRO)/libogc/lib/wii $(DEVKITPRO)/portlibs/wii/lib $(DEVKITPRO)/portlibs/ppc/lib

CFLAGS  := -g -O2 -Wall $(MACHDEP) $(foreach d,$(INCLUDES),-I$(d))
LDFLAGS := -g $(MACHDEP) $(foreach d,$(LIBDIRS),-L$(d)) -Wl,-Map,$(BUILD)/$(TARGET).map
LIBS := -lgrrlib -lfat -lfreetype -lbrotlidec -lbrotlicommon -lbz2 -lpng -ljpeg -lz -lwiiuse -lbte -logc -lm

CFILES  := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
OFILES  := $(CFILES:.c=.o)

.PHONY: all clean

all: $(DIST)/$(TARGET).dol

$(DIST)/$(TARGET).dol: $(BUILD)/$(TARGET).elf
	elf2dol $< $@

$(BUILD)/$(TARGET).elf: $(OFILES)
	@mkdir -p $(BUILD) $(DIST)
	$(CC) $(LDFLAGS) $(addprefix $(BUILD)/,$(OFILES)) $(LIBS) -o $@

%.o: $(SOURCES)/%.c
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $(BUILD)/$@

clean:
	rm -rf $(BUILD) $(DIST) $(TARGET).dol $(TARGET).elf $(TARGET).map

run: $(DIST)/$(TARGET).dol
	flatpak run org.DolphinEmu.dolphin-emu -b -e $(TARGET).dol