CXX ?= c++
CXXFLAGS ?= -std=c++17 -I src
SRCS = src/entity.cpp src/user.cpp src/main.cpp
TARGET = agency_app

all: $(TARGET)

$(TARGET): $(SRCS) src/*.h
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe
