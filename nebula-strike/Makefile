CC      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
CFLAGS  = -mcpu=arm7tdmi -mthumb -O2 -ffreestanding -nostdlib -fno-builtin \
          -fno-unwind-tables -fno-asynchronous-unwind-tables -g -Wall -Wextra \
          -Isrc -Isrc/gen
ASFLAGS = -mcpu=arm7tdmi -marm
LDFLAGS = -mcpu=arm7tdmi -nostdlib -T src/linker.ld -Wl,-Map=build/nebula-strike.map

TARGET  = nebula-strike
SRCS    = $(wildcard src/*.c)
OBJS    = build/crt0.o $(patsubst src/%.c,build/%.o,$(SRCS)) build/assets.o build/music.o

all: $(TARGET).gba

build:
	mkdir -p build

build/crt0.o: src/crt0.s | build
	$(CC) $(ASFLAGS) -c $< -o $@

build/%.o: src/%.c | build
	$(CC) $(CFLAGS) -c $< -o $@

build/assets.o: src/gen/assets.c src/gen/assets.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/music.o: src/gen/music.c src/gen/music.h | build
	$(CC) $(CFLAGS) -c $< -o $@

build/$(TARGET).elf: $(OBJS) src/linker.ld
	$(CC) $(LDFLAGS) $(OBJS) -o $@ -lgcc

$(TARGET).gba: build/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@
	python3 tools/gbafix.py $@

assets:
	cd tools && python3 gen_assets.py

music:
	cd tools && python3 gen_music.py

clean:
	rm -rf build $(TARGET).gba

.PHONY: all assets music clean
