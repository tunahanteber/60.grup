CC = gcc
CPPFLAGS += -D_POSIX_C_SOURCE=200809L -Isrc
CFLAGS += -std=c11 -Wall -Wextra -Wpedantic -g -pthread
LDLIBS += -pthread

TARGET := simulator
SOURCES := $(wildcard src/*.c src/common/*.c)
OBJECTS := $(patsubst src/%.c,build/%.o,$(SOURCES))

.PHONY: all test clean
all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

# Başlık dosyaları değişince yalnızca etkilenen nesneleri yenile.
build/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

test: $(TARGET)
	bash tests/config_test.sh ./$(TARGET)

clean:
	rm -rf build $(TARGET)

-include $(OBJECTS:.o=.d)
