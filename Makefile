CC ?= gcc
CFLAGS ?= -O2 -Wall

all: libmali_cl_icd.so icdprobe

libmali_cl_icd.so: mali_cl_icd.c
	$(CC) $(CFLAGS) -shared -fPIC -Wl,-Bsymbolic -o $@ $< -ldl -lpthread

icdprobe: icdprobe.c
	$(CC) $(CFLAGS) -o $@ $< -ldl

clean:
	rm -f libmali_cl_icd.so icdprobe

.PHONY: all clean
