/* OpenCL ICD shim: exposes the Android Mali OpenCL driver
 * (/vendor/lib64/egl/libGLES_mali.so), loaded through libhybris, to the glibc
 * ocl-icd loader.
 *
 * SPDX-License-Identifier: MIT */
#define CL_TARGET_OPENCL_VERSION 300
#include <CL/cl.h>
#include <CL/cl_ext.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void *(*h_dlopen)(const char *, int);
static void *(*h_dlsym)(void *, const char *);
static const char *(*h_dlerror)(void);
static void *mali;
static void *(CL_API_CALL *m_gefa)(const char *);
static cl_int (CL_API_CALL *m_icdget)(cl_uint, cl_platform_id *, cl_uint *);
static pthread_once_t once = PTHREAD_ONCE_INIT;
static int dbg;

static void init(void) {
    dbg = getenv("MALI_ICD_DEBUG") != NULL;
    const char *lib = getenv("MALI_ICD_LIB");
    if (!lib) lib = "/vendor/lib64/egl/libGLES_mali.so";
    void *hc = dlopen("libhybris-common.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!hc) { fprintf(stderr, "mali_icd: %s\n", dlerror()); return; }
    h_dlopen = dlsym(hc, "android_dlopen");
    h_dlsym = dlsym(hc, "android_dlsym");
    h_dlerror = dlsym(hc, "android_dlerror");
    if (!h_dlopen || !h_dlsym) { fprintf(stderr, "mali_icd: no android_dlopen\n"); return; }
    mali = h_dlopen(lib, RTLD_NOW);
    if (!mali) { fprintf(stderr, "mali_icd: android_dlopen(%s): %s\n", lib, h_dlerror ? h_dlerror() : "?"); return; }
    m_gefa = h_dlsym(mali, "clGetExtensionFunctionAddress");
    m_icdget = h_dlsym(mali, "clIcdGetPlatformIDsKHR");
    if (!m_icdget && m_gefa) m_icdget = m_gefa("clIcdGetPlatformIDsKHR");
    if (dbg) fprintf(stderr, "mali_icd: %s loaded, gefa=%p icdget=%p\n", lib, (void *)m_gefa, (void *)m_icdget);
}

/* Internal function: a reference to the exported name from this library
 * could resolve to the function of the same name in ocl-icd itself. */
static cl_int CL_API_CALL icd_get(cl_uint n, cl_platform_id *p, cl_uint *np) {
    pthread_once(&once, init);
    if (!m_icdget) return CL_PLATFORM_NOT_FOUND_KHR;
    cl_int r = m_icdget(n, p, np);
    if (dbg) fprintf(stderr, "mali_icd: clIcdGetPlatformIDsKHR -> %d (n=%u)\n", r, np ? *np : 0);
    return r;
}

CL_API_ENTRY void *CL_API_CALL
clGetExtensionFunctionAddress(const char *name) {
    pthread_once(&once, init);
    if (dbg) fprintf(stderr, "mali_icd: gefa(%s)\n", name ? name : "null");
    if (name && !strcmp(name, "clIcdGetPlatformIDsKHR")) return (void *)icd_get;
    void *f = m_gefa ? m_gefa(name) : NULL;
    /* The driver returns only extensions through gefa, but ocl-icd also asks
     * for core functions (clGetPlatformInfo) this way, so look them up in the
     * driver library itself. */
    if (!f && mali && name) f = h_dlsym(mali, name);
    return f;
}

CL_API_ENTRY cl_int CL_API_CALL
clIcdGetPlatformIDsKHR(cl_uint n, cl_platform_id *p, cl_uint *np) { return icd_get(n, p, np); }

CL_API_ENTRY cl_int CL_API_CALL
clGetPlatformInfo(cl_platform_id p, cl_platform_info i, size_t n, void *v, size_t *r) {
    pthread_once(&once, init);
    cl_int (CL_API_CALL *f)(cl_platform_id, cl_platform_info, size_t, void *, size_t *) =
        mali ? h_dlsym(mali, "clGetPlatformInfo") : NULL;
    return f ? f(p, i, n, v, r) : CL_INVALID_PLATFORM;
}
