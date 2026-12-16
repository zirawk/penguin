@echo off
gcc -c sqlite/sqlite3.c -o sqlite/sqlite3.o -DSQLITE_THREADSAFE=0
g++ -o penguin.exe -std=c++20 -O2 *.cpp native/*.cpp sqlite/sqlite3.o
