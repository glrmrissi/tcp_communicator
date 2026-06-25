CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra
LIBS = -lssl -lcrypto

TARGET = comunicador

SRC = main.cpp logger/logger.cpp

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET) $(LIBS)

clean:
	rm -f $(TARGET)