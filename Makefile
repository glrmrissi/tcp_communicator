CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -I include
LIBS = -lssl -lcrypto

BUILD_DIR = build

SERVER_TARGET = $(BUILD_DIR)/server
CLIENT_TARGET = $(BUILD_DIR)/client

LOGGER_SRC = logger/logger.cpp
CRYPTO_SRC = crypto/crypto.cpp

SERVER_SRC = main.cpp $(LOGGER_SRC) $(CRYPTO_SRC)
CLIENT_SRC = client.cpp $(LOGGER_SRC)

all: $(SERVER_TARGET) $(CLIENT_TARGET)

$(SERVER_TARGET): $(SERVER_SRC)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(SERVER_SRC) -o $(SERVER_TARGET) $(LIBS)

$(CLIENT_TARGET): $(CLIENT_SRC)
	@mkdir -p $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(CLIENT_SRC) -o $(CLIENT_TARGET)

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all clean