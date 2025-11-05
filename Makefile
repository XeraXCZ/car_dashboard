CC = gcc
FLAGS = -Wall -O3





bin/hud.o: src/hud.c bin/framebuffer.o #libs/font8x8_basic.o
	${CC} ${FLAGS} $^ -lm -o $@


bin/framebuffer.o: src/framebuffer.c #libs/font8x8_basic.o
	${CC} ${FLAGS} -c $^ -o $@


#libs/font8x8_basic.o: libs/font8x8_basic.c
#	${CC} ${FLAGS} -c $^ -o $@
	
