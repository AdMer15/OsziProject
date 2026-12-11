# Kommandozeilen-Build (alternativ zu STM32CubeIDE): make
TARGET  = oszi
PREFIX  = arm-none-eabi-
CC      = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy
SIZE    = $(PREFIX)size
BUILD   = build

SRCS  = $(wildcard Core/Src/*.c) $(wildcard Drivers/STM32L4xx_HAL_Driver/Src/*.c)
ASRCS = Core/Startup/startup_stm32l432kcux.s

CPU    = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
DEFS   = -DUSE_HAL_DRIVER -DSTM32L432xx
INCS   = -ICore/Inc -IDrivers/STM32L4xx_HAL_Driver/Inc -IDrivers/STM32L4xx_HAL_Driver/Inc/Legacy \
         -IDrivers/CMSIS/Device/ST/STM32L4xx/Include -IDrivers/CMSIS/Include
CFLAGS = $(CPU) $(DEFS) $(INCS) -Os -g3 -Wall -ffunction-sections -fdata-sections -std=gnu11
LDFLAGS = $(CPU) -TSTM32L432KCUX_FLASH.ld --specs=nano.specs --specs=nosys.specs -Wl,--gc-sections \
          -Wl,-Map=$(BUILD)/$(TARGET).map -Wl,--print-memory-usage -lm

OBJS = $(addprefix $(BUILD)/,$(SRCS:.c=.o)) $(addprefix $(BUILD)/,$(ASRCS:.s=.o))

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).bin

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.s
	@mkdir -p $(dir $@)
	$(CC) $(CPU) -x assembler-with-cpp -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS)
	$(CC) $(OBJS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

clean:
	rm -rf $(BUILD)

.PHONY: all clean
