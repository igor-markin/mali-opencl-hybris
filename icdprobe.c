/* Minimal probe: loads the shim directly (no ocl-icd) and prints the platform name.
 * Usage: ./icdprobe /path/to/libmali_cl_icd.so
 * SPDX-License-Identifier: MIT */
#include <dlfcn.h>
#include <stdio.h>
typedef int (*F)(unsigned, void **, unsigned *);
typedef int (*GI)(void *, unsigned, size_t, void *, size_t *);
int main(int c, char **v) {
    void *h = dlopen(v[1], RTLD_NOW); if (!h) { printf("%s\n", dlerror()); return 1; }
    void *(*gefa)(const char *) = dlsym(h, "clGetExtensionFunctionAddress");
    F f = (F)gefa("clIcdGetPlatformIDsKHR");
    unsigned n = 0; int r = f(0, 0, &n); printf("icdget r=%d n=%u\n", r, n);
    void *p[4]; r = f(4, p, &n); printf("r=%d n=%u p0=%p disp=%p\n", r, n, p[0], n ? *(void **)p[0] : 0);
    if (n) { void **disp = *(void ***)p[0]; GI gi = (GI)disp[1]; char s[256] = {0}; r = gi(p[0], 0x0902, 256, s, 0); printf("name r=%d %s\n", r, s); }
    return 0;
}
