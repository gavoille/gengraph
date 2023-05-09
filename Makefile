CFLAGS = `pkg-config --cflags libbsd-overlay 2> /dev/null`
LDLIBS = -lm `pkg-config --libs libbsd-overlay 2> /dev/null`

all: gengraph

gengraph: gengraph.c

clean:
	$(RM) gengraph
