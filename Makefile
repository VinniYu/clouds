LDFLAGS_COMMON = -framework GLUT -framework OpenGL -lstdc++
CFLAGS_COMMON  = -c -Wall -I./ -O3 -DGL_SILENCE_DEPRECATION -I/opt/homebrew/include

# Compiler
CC      = g++
CFLAGS  = ${CFLAGS_COMMON}
LDFLAGS = ${LDFLAGS_COMMON}

# Executable name
EXECUTABLE = raymarch

# Source files
SOURCES = main.cpp CLOUD_SIM.cpp
OBJECTS = $(SOURCES:.cpp=.o)

# Default target
all: $(SOURCES) $(EXECUTABLE)

# Build rules
$(EXECUTABLE): $(OBJECTS)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@

# Generic rule for .cpp -> .o
.cpp.o:
	$(CC) $(CFLAGS) $< -o $@

# Clean rule
clean:
	rm -f *.o $(EXECUTABLE)
