# Сборка: make      Запуск: make run
coursework: main.cpp
	g++ -std=c++17 -O2 -Wall -Iinclude main.cpp -Llib -lbdd -o coursework

run: coursework
	./coursework

clean:
	rm -f coursework
