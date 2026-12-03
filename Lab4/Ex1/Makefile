ifneq ($(KERNELRELEASE),)
obj-m := simplebuf.o
else
KDIR ?= $(HOME)/linux-5.15.163
KERNEL_ARGS ?=
GUEST ?= student@localhost
PORT ?= 2222
CC ?= gcc

.PHONY: all load test unload clean

all:
	$(MAKE) -C $(KDIR) M=$(CURDIR) $(KERNEL_ARGS) modules

test_simplebuf: test_simplebuf.c
	$(CC) -Wall -Wextra -O2 $< -o $@

load: all
	scp -P $(PORT) simplebuf.ko guest_setup.sh $(GUEST):~/
	ssh -tt -p $(PORT) $(GUEST) 'sh ~/guest_setup.sh'

test: test_simplebuf
	scp -P $(PORT) test_simplebuf $(GUEST):~/
	ssh -p $(PORT) $(GUEST) '~/test_simplebuf'

unload:
	ssh -tt -p $(PORT) $(GUEST) 'sudo rmmod simplebuf && sudo rm -f /dev/simplebuf'

clean:
	$(MAKE) -C $(KDIR) M=$(CURDIR) clean
	rm -f test_simplebuf
endif