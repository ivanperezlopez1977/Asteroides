# Makefile de Asteroides
#
#   make         compila el juego
#   make run     compila (si hace falta) y lo ejecuta
#   make clean   borra el ejecutable
#
# Funciona en Linux y en Windows, tanto con el make de MSYS2
# (terminal UCRT64) como con mingw32-make desde PowerShell o CMD.

CC     = gcc
CFLAGS = -Wall -Wextra
SRC    = main.c

ifeq ($(OS),Windows_NT)
    TARGET = asteroides.exe
    LDLIBS = -lraylib -lopengl32 -lgdi32 -lwinmm
    # Si make usa una shell de tipo Unix (sh), "echo" quita las comillas;
    # si usa CMD, las deja. Así sabemos qué órdenes podemos usar.
    ifeq ($(shell echo "x"),x)
        RM  = rm -f
        RUN = ./$(TARGET)
    else
        RM  = del /Q
        RUN = $(TARGET)
    endif
else
    TARGET = asteroides
    LDLIBS = -lraylib -lm
    RM     = rm -f
    RUN    = ./$(TARGET)
endif

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDLIBS)

run: $(TARGET)
	$(RUN)

clean:
	$(if $(wildcard $(TARGET)),$(RM) $(TARGET))
