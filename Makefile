TARGET_BIN=bin/file_explorer.exe
TAG=`pkg-config --cflags --libs gtk+-3.0`
CC = gcc -o


compile:
	$(CC) $(TARGET_BIN) src/main.c $(TAG)
	$(TARGET_BIN)