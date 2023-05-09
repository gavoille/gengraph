CFLAGS = `pkg-config --cflags libbsd-overlay 2> /dev/null`
LDLIBS = -lm `pkg-config --libs libbsd-overlay 2> /dev/null`

all: gengraph gengraph.html

gengraph: gengraph.c

gengraph.html:
	cd scripts && awk -f do_help.awk ../gengraph.c > ../gengraph.html

clean:
	$(RM) gengraph gengraph.html
