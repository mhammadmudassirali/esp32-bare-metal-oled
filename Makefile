CC      = xtensa-esp32-elf-gcc
ESPTOOL = esptool
PORT    = /dev/ttyUSB0
BAUD    = 115200

CFLAGS  = -O2 -mabi=call0 -nostdlib -ffreestanding -Wall -Wextra
LDFLAGS = -T link.ld

SRCS    = vectors.S main.c
ELF     = app.elf
BIN     = app.bin

all: $(BIN)

$(ELF): $(SRCS) link.ld
	$(CC) $(CFLAGS) $(LDFLAGS) $(SRCS) -o $(ELF)

$(BIN): $(ELF)
	$(ESPTOOL) --chip esp32 elf2image --flash_mode dio $(ELF) -o $(BIN)

flash: $(BIN)
	$(ESPTOOL) --chip esp32 -p $(PORT) --no-stub write_flash --flash_mode dio 0x1000 $(BIN)

monitor:
	python3 -m serial.tools.miniterm --raw $(PORT) $(BAUD)

run: flash monitor

clean:
	rm -f $(ELF) $(BIN)

.PHONY: all flash monitor run clean
