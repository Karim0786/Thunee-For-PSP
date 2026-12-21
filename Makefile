TARGET = Thunee
OBJS = main.o

CXXFLAGS = -O2 -G0 -Wall -Wextra -fno-exceptions -fno-rtti
CFLAGS = -O2 -G0 -Wall -Wextra
ASFLAGS = $(CFLAGS)

LIBS = -lpspdebug -lpspdisplay -lpspctrl -lpspkernel

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Thunee

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
