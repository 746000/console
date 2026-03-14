# Простой Makefile для чат-приложения
CXX = g++
CXXFLAGS = -std=c++11 -Wall
LDFLAGS = -lws2_32 -pthread

all: server.exe client.exe

server.exe: server.cpp
	$(CXX) $(CXXFLAGS) server.cpp -o server.exe $(LDFLAGS)

client.exe: client.cpp
	$(CXX) $(CXXFLAGS) client.cpp -o client.exe $(LDFLAGS)

clean:
	del server.exe client.exe

.PHONY: all clean