obj-m += cofre.o

KDIR := $(HOME)/kernel/linux
PWD  := $(shell pwd)

all: modules test_cofre

modules:
	$(MAKE) -C $(KDIR) M=$(PWD) modules

test_cofre: test_cofre.c cofre_ioctl.h
	gcc -static -Wall -o test_cofre test_cofre.c

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f test_cofre

.PHONY: all modules clean
