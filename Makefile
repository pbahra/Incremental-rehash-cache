CXX = g++
CXXFLAGS = -Wall -g

mytest: cache.o mytest.o
	$(CXX) $(CXXFLAGS) cache.o mytest.o -o mytest

cache.o: cache.h cache.cpp
	$(CXX) $(CXXFLAGS) -c cache.cpp

mytest.o: cache.h mytest.cpp
	$(CXX) $(CXXFLAGS) -c mytest.cpp

run:
	./mytest

valgrind:
	valgrind --leak-check=full ./mytest

clean:
	rm -f mytest *.o