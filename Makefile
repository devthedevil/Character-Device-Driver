
obj-m += chardev.o

KDIR ?= /lib/modules/$(shell uname -r)/build

all:
	make -C $(KDIR) M=$(PWD) modules

clean:
	make -C $(KDIR) M=$(PWD) clean

install: all
	sudo insmod chardev.ko

uninstall:
	sudo rmmod chardev

reload: uninstall install

