CXX ?= g++
LIBS ?= -lsqlite3
all: attendance
attendance: src/main.cpp
	$(CXX) -std=c++17 -O2 -Wall -pthread src/main.cpp -o attendance $(LIBS)
clean:
	rm -f attendance attendance.db
