SRC=main.cpp
all:
	g++ -std=c++20 -o galayac $(SRC)
	./galayac main.gala
leaks:
	valgrind --leak-check=full ./galayac main.gala
