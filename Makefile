CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2
LDFLAGS  :=

# Auto-detect Windows (MinGW đặt biến môi trường OS=Windows_NT)
ifeq ($(OS),Windows_NT)
    TARGET  := pw.exe
    LDFLAGS += -lbcrypt -static
else
    TARGET  := pw
    LDFLAGS += -lm
endif

SRC := src/main.cpp

.PHONY: all clean install uninstall test

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS)

install: $(TARGET)
ifneq ($(OS),Windows_NT)
	install -m 755 $(TARGET) /usr/local/bin/$(TARGET)
else
	@echo "Windows: copy $(TARGET) vào thư mục trong PATH (ví dụ C:\\Windows\\System32\\)"
endif

uninstall:
ifneq ($(OS),Windows_NT)
	rm -f /usr/local/bin/$(TARGET)
else
	@echo "Windows: xóa $(TARGET) khỏi thư mục PATH của bạn"
endif

test: $(TARGET)
	bash tests/test.sh

clean:
	rm -f pw pw.exe
