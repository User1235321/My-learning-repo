build:
	g++ Lab"$n"/src/*.cpp -lglut -lGL -lGLU -lGLEW -O2 -o main

run:
	clear
	clang-format -i Lab"$n"/src/*.cpp
	make build
	./main
	rm main

cbuild:
	g++ CourseWork/src/*.cpp -lglut -lGL -lGLU -lGLEW -O2 -o main

crun:
	clear
	clang-format -i CourseWork/src/*.cpp
	make cbuild
	./main
	rm main
