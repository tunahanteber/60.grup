CC = gcc
CPPFLAGS += -D_POSIX_C_SOURCE=200809L -Isrc
CFLAGS += -std=c11 -Wall -Wextra -Wpedantic -g -pthread
LDLIBS += -pthread

TARGET := simulator
SOURCES := $(wildcard src/*.c src/common/*.c)
OBJECTS := $(patsubst src/%.c,build/%.o,$(SOURCES))

.PHONY: all derle calistir test deney clean
all derle: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

# Başlık dosyaları değişince yalnızca etkilenen nesneleri yenile.
build/%.o: src/%.c
	@mkdir -p $(@D)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

# İki saniyelik örnek, deney günlüklerinin üzerine yazmaz.
calistir: $(TARGET)
	./$(TARGET) --run configs/experiment1.txt --seconds 2

test: $(TARGET)
	bash tests/config_test.sh ./$(TARGET)
	bash tests/tampon_test.sh
	bash tests/izleme_birim_test.sh
	bash tests/izleme_test.sh

# Beş deneyi yapılandırma dosyalarındaki tam sürelerle çalıştır.
deney: $(TARGET)
	bash tests/deneyleri_calistir.sh

clean:
	rm -rf build $(TARGET)

-include $(OBJECTS:.o=.d)
