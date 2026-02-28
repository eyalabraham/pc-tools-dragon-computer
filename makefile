#
# makefile for Dragon Computer Linux CLI utilities
#

# gcc -O3 -Wall -c -fmessage-length=0 -MMD -MP -MF"cas-file-parser.d" -MT"cas-file-parser.o" -o "cas-file-parser.o" "../cas-file-parser.c"
# gcc -O3 -Wall -c -fmessage-length=0 -MMD -MP -MF"$(@:%.o=%.d)"      -MT"$(@)"              -o "$@"                "$<"

# Directories
BASE = .
INC = $(BASE)/inc
BUILD = $(BASE)/build

# Options
OPT = -Wall -O2 -I $(INC)
#OPT = -Wall -g -I $(INC)
DEP = 

# Targets
%.o: %.c
	gcc $(OPT) -c -o $(BUILD)/$@ $<

all: drext drdtok

drext: drext.c cas.c vdk.c utils.c
	gcc $(OPT) $^ -o $(BUILD)/$@

drdtok: drdtok.c utils.c
	gcc $(OPT) $^ -o $(BUILD)/$@

clean:
	rm $(BUILD)/*.o

.PHONY: all clean
