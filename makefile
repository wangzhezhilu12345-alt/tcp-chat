.PHONY: all clean
all: client server
client: tcpclient.cc
	g++ -o $@ $^ -std=c++20 -pthread
server: tcpserver.cc
	g++ -o $@ $^ -std=c++20 -pthread
clean:
	rm -f client server 