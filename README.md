# mali-opencl-hybris

An OpenCL ICD shim that lets ordinary glibc Linux programs use the **Android
Mali OpenCL driver** on phones running a libhybris-based Linux (Ubuntu Touch).

The vendor driver (`/vendor/lib64/egl/libGLES_mali.so`) is built against
Android's bionic libc, so a glibc program cannot `dlopen` it. libhybris can
load bionic libraries, but on Ubuntu Touch it only bridges EGL/GLES, not
OpenCL. This shim is a tiny ICD for the standard
[ocl-icd](https://github.com/OCL-dev/ocl-icd) loader: it loads the Mali
driver through `android_dlopen` from `libhybris-common` and hands its platform
to ocl-icd. After that, every OpenCL call goes straight to the driver through
its own dispatch table.

## Tested on

| | |
|---|---|
| Phone | Xiaomi Redmi Note 8 Pro (MediaTek Helio G90T, MT6785) |
| GPU | Mali-G76 MC4, driver r20p0, OpenCL 2.1 |
| OS | Ubuntu Touch, Ubuntu 24.04 base, libhybris 0.1.0+git20250630 (ubports 24.04) |
| Loader | ocl-icd 2.3.2 |

`clinfo -l`:

```
Platform #0: ARM Platform
 `-- Device #0: Mali-G76 MC4 r0p0
```

Used in practice to run [llama.cpp's OpenCL backend](https://github.com/igor-markin/llama-cpp-opencl-mali)
on this GPU.

## Build

Needs `gcc`, `make` and the OpenCL headers (`opencl-headers` on Debian/Ubuntu).

```sh
make            # builds libmali_cl_icd.so and icdprobe
```

## Install

ocl-icd looks for `*.icd` files, each holding the absolute path to an ICD
library. To avoid touching `/etc/OpenCL/vendors`, point it at your own folder:

```sh
sudo mkdir -p /opt/mali-opencl-hybris/vendors
sudo cp libmali_cl_icd.so /opt/mali-opencl-hybris/
cp mali.icd.example /opt/mali-opencl-hybris/vendors/mali.icd   # edit the path if needed
export OCL_ICD_VENDORS=/opt/mali-opencl-hybris/vendors
clinfo -l
```

Programs also need the ocl-icd loader (`ocl-icd-libopencl1`) and access to
`/dev/mali0`. We ran them as root.

## Check without ocl-icd

```sh
./icdprobe ./libmali_cl_icd.so
# icdget r=0 n=1
# name r=0 ARM Platform
```

## Environment variables

| Variable | Meaning |
|---|---|
| `MALI_ICD_LIB` | Path to the vendor driver, default `/vendor/lib64/egl/libGLES_mali.so` |
| `MALI_ICD_DEBUG` | Any value: log driver loading and ICD calls to stderr |

## Notes

- The driver prints `library "libpq_cust.so" not found` on load. It is
  harmless.
- r20p0 quirks seen with llama.cpp: no non-uniform work-groups (error -54
  when the global size is not a multiple of the local one), max work-group
  384, subgroup size 8, `arm_dot` without `arm_dot_acc`,
  `CL_PROFILING_COMMAND_COMPLETE` unsupported (-30).
- The shim exports three functions: `clIcdGetPlatformIDsKHR`,
  `clGetExtensionFunctionAddress` and `clGetPlatformInfo`. Everything else
  comes from the driver.

## License

MIT, see [LICENSE](LICENSE). The Mali driver itself is proprietary and is
not part of this repository. The shim only loads it at run time from the
phone's vendor partition. [libhybris](https://github.com/libhybris/libhybris)
(Apache-2.0) is used at run time through `libhybris-common` and is not
included either.
