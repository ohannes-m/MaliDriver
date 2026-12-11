/*
 * kbase_adapter.c — kbase JM adapter implementation for Mali-G76 MC4 (Bifrost v7)
 *
 * Implements verified IOCTLs from DEC-009 research across:
 * - zenithblue-oss/panvk-kbase-android (panvk-kbase-v26.3.1)
 * - JimVulkan/mali-panvk (Mesa 27.0-devel)
 * - whaltermc/panvk (kbase KMD backend)
 * - LukeValen/panvk-android (JM atom 48 bytes)
 */

#include "kbase_adapter.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <errno.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

/* Linux _IO macros */
#ifndef _IOC
#define _IOC(dir, type, nr, size) \
    (((dir) << 30) | ((type) << 8) | ((nr) << 0) | ((size) << 16))
#define _IOC_NONE  0
#define _IOC_READ  1
#define _IOC_WRITE 2
#define _IO(type, nr)       _IOC(_IOC_NONE,  (type), (nr), 0)
#define _IOR(type, nr, sz)  _IOC(_IOC_READ,  (type), (nr), sizeof(sz))
#define _IOW(type, nr, sz)  _IOC(_IOC_WRITE, (type), (nr), sizeof(sz))
#define _IOWR(type, nr, sz) _IOC(_IOC_READ|_IOC_WRITE, (type), (nr), sizeof(sz))
#endif

/* ---------------------------------------------------------------------------
 * Internal Structures
 * --------------------------------------------------------------------------- */

struct kbase_device {
    int fd;
    struct kbase_version_check version;
    struct kbase_gpu_props gpu_props;
    size_t atom_stride;        /* Probed at runtime: 48/56/64/72 */
    int workarounds_applied;   /* Bifrost v7 workarounds */
};

struct kbase_context {
    kbase_device_t *dev;
    int fd;
    uint32_t ctx_id;
    uint32_t flags;
};

/* ---------------------------------------------------------------------------
 * Helper: ioctl wrapper with error handling
 * --------------------------------------------------------------------------- */

static int kbase_ioctl(int fd, unsigned long request, void *arg, const char *name)
{
    int ret = ioctl(fd, request, arg);
    if (ret < 0) {
        /* Don't spam for expected failures (e.g., JIT_INIT) */
        if (errno != ENOMEM || request != KBASE_IOCTL_MEM_JIT_INIT) {
            fprintf(stderr, "[kbase] ioctl %s failed: %s (errno=%d)\n",
                    name, strerror(errno), errno);
        }
    }
    return ret;
}

/* ---------------------------------------------------------------------------
 * Device Open/Close
 * --------------------------------------------------------------------------- */

kbase_device_t *kbase_device_open(void)
{
    kbase_device_t *dev = calloc(1, sizeof(kbase_device_t));
    if (!dev) return NULL;

    dev->fd = open("/dev/mali0", O_RDWR | O_CLOEXEC);
    if (dev->fd < 0) {
        fprintf(stderr, "[kbase] Failed to open /dev/mali0: %s\n", strerror(errno));
        free(dev);
        return NULL;
    }

    /* Version check handshake */
    if (kbase_device_version_check(dev, &dev->version) < 0) {
        fprintf(stderr, "[kbase] Version check failed\n");
        close(dev->fd);
        free(dev);
        return NULL;
    }

    /* Get GPU properties */
    if (kbase_device_get_gpu_props(dev, &dev->gpu_props) < 0) {
        fprintf(stderr, "[kbase] GPU props query failed\n");
    }

    /* Probe atom stride at runtime */
    dev->atom_stride = kbase_probe_atom_stride(dev);
    fprintf(stderr, "[kbase] Probed atom stride: %zu bytes\n", dev->atom_stride);

    /* Apply Bifrost v7 workarounds */
    kbase_g76_apply_workarounds(dev);

    return dev;
}

void kbase_device_close(kbase_device_t *dev)
{
    if (dev) {
        if (dev->fd >= 0) close(dev->fd);
        free(dev);
    }
}

/* ---------------------------------------------------------------------------
 * Version Check (IOCTL 0)
 * --------------------------------------------------------------------------- */

int kbase_device_version_check(kbase_device_t *dev, struct kbase_version_check *out)
{
    struct kbase_version_check vc = {0};
    int ret = kbase_ioctl(dev->fd, KBASE_IOCTL_VERSION_CHECK_JM, &vc, "VERSION_CHECK_JM");
    if (ret == 0 && out) *out = vc;
    return ret;
}

/* ---------------------------------------------------------------------------
 * GPU Properties (IOCTL 3)
 * --------------------------------------------------------------------------- */

int kbase_device_get_gpu_props(kbase_device_t *dev, struct kbase_gpu_props *out)
{
    struct kbase_gpu_props props = {0};
    int ret = kbase_ioctl(dev->fd, KBASE_IOCTL_GET_GPUPROPS, &props, "GET_GPUPROPS");
    if (ret == 0 && out) *out = props;
    return ret;
}

/* ---------------------------------------------------------------------------
 * CPU/GPU Time Correlation (IOCTL 44)
 * --------------------------------------------------------------------------- */

int kbase_device_get_cpu_gpu_timeinfo(kbase_device_t *dev, struct kbase_cpu_gpu_timeinfo *out)
{
    struct kbase_cpu_gpu_timeinfo ti = {0};
    int ret = kbase_ioctl(dev->fd, KBASE_IOCTL_GET_CPU_GPU_TIMEINFO, &ti, "GET_CPU_GPU_TIMEINFO");
    if (ret == 0 && out) *out = ti;
    return ret;
}

/* ---------------------------------------------------------------------------
 * Context Create/Destroy
 * --------------------------------------------------------------------------- */

kbase_context_t *kbase_context_create(kbase_device_t *dev, uint32_t flags)
{
    kbase_context_t *ctx = calloc(1, sizeof(kbase_context_t));
    if (!ctx) return NULL;

    ctx->dev = dev;
    ctx->flags = flags;

    /* Context uses same fd as device in JM model (no separate fd per context) */
    ctx->fd = dev->fd;

    struct kbase_set_flags sf = {
        .flags = flags,
        .reserved = 0
    };

    if (kbase_ioctl(ctx->fd, KBASE_IOCTL_SET_FLAGS, &sf, "SET_FLAGS") < 0) {
        free(ctx);
        return NULL;
    }

    /* Get context ID */
    uint32_t ctx_id = 0;
    if (kbase_ioctl(ctx->fd, KBASE_IOCTL_GET_CONTEXT_ID, &ctx_id, "GET_CONTEXT_ID") == 0) {
        ctx->ctx_id = ctx_id;
    }

    return ctx;
}

void kbase_context_destroy(kbase_context_t *ctx)
{
    if (ctx) {
        /* Context cleanup - no separate close in JM model */
        free(ctx);
    }
}

/* ---------------------------------------------------------------------------
 * Job Submit (IOCTL 2) - JM Atoms
 * --------------------------------------------------------------------------- */

int kbase_context_submit(kbase_context_t *ctx, const struct kbase_job_submit *submit)
{
    if (!ctx || !submit) return -EINVAL;

    /* Validate atom stride matches probed value */
    if (submit->atom_stride != ctx->dev->atom_stride) {
        fprintf(stderr, "[kbase] Atom stride mismatch: submit=%u, probed=%zu\n",
                submit->atom_stride, ctx->dev->atom_stride);
        return -EINVAL;
    }

    return kbase_ioctl(ctx->fd, KBASE_IOCTL_JOB_SUBMIT, (void *)submit, "JOB_SUBMIT");
}

int kbase_context_wait_idle(kbase_context_t *ctx, uint64_t timeout_ns)
{
    /* Drain via fence wait on last submitted job */
    /* For now, simple implementation - could use sync_file */
    (void)ctx;
    (void)timeout_ns;
    return 0;  /* Placeholder */
}

/* ---------------------------------------------------------------------------
 * Memory Allocation (IOCTLs 5, 6, 7, 14, 15, 20, 21, 22, 38)
 * --------------------------------------------------------------------------- */

int kbase_mem_alloc(kbase_context_t *ctx, struct kbase_mem_alloc *alloc)
{
    if (!ctx || !alloc) return -EINVAL;
    return kbase_ioctl(ctx->fd, KBASE_IOCTL_MEM_ALLOC, alloc, "MEM_ALLOC");
}

int kbase_mem_query(kbase_context_t *ctx, struct kbase_mem_query *query)
{
    if (!ctx || !query) return -EINVAL;
    return kbase_ioctl(ctx->fd, KBASE_IOCTL_MEM_QUERY, query, "MEM_QUERY");
}

int kbase_mem_free(kbase_context_t *ctx, const struct kbase_mem_free *free_info)
{
    if (!ctx || !free_info) return -EINVAL;
    return kbase_ioctl(ctx->fd, KBASE_IOCTL_MEM_FREE, (void *)free_info, "MEM_FREE");
}

int kbase_mem_sync(kbase_context_t *ctx, const struct kbase_mem_sync *sync)
{
    if (!ctx || !sync) return -EINVAL;
    return kbase_ioctl(ctx->fd, KBASE_IOCTL_MEM_SYNC, (void *)sync, "MEM_SYNC");
}

int kbase_mem_commit(kbase_context_t *ctx, const struct kbase_mem_commit *commit)
{
    if (!ctx || !commit) return -EINVAL;
    return kbase_ioctl(ctx->fd, KBASE_IOCTL_MEM_COMMIT, (void *)commit, "MEM_COMMIT");
}

int kbase_mem_alias(kbase_context_t *ctx, const struct kbase_mem_alias *alias)
{
    if (!ctx || !alias) return -EINVAL;
    return kbase_ioctl(ctx->fd, KBASE_IOCTL_MEM_ALIAS, (void *)alias, "MEM_ALIAS");
}

int kbase_mem_import(kbase_context_t *ctx, struct kbase_mem_import *import)
{
    if (!ctx || !import) return -EINVAL;
    return kbase_ioctl(ctx->fd, KBASE_IOCTL_MEM_IMPORT, import, "MEM_IMPORT");
}

int kbase_mem_exec_init(kbase_context_t *ctx, const struct kbase_mem_exec_init *exec_init)
{
    if (!ctx || !exec_init) return -EINVAL;
    return kbase_ioctl(ctx->fd, KBASE_IOCTL_MEM_EXEC_INIT, (void *)exec_init, "MEM_EXEC_INIT");
}

/* ---------------------------------------------------------------------------
 * Fence/Sync Operations
 * --------------------------------------------------------------------------- */

int kbase_fence_validate(kbase_context_t *ctx, int32_t fd)
{
    if (!ctx) return -EINVAL;
    struct kbase_fence_validate fv = { .fd = fd, .reserved = 0 };
    return kbase_ioctl(ctx->fd, KBASE_IOCTL_FENCE_VALIDATE, &fv, "FENCE_VALIDATE");
}

int kbase_fence_signal(kbase_context_t *ctx, int32_t fd)
{
    if (!ctx) return -EINVAL;
    struct kbase_fence_signal fs = { .fd = fd, .reserved = 0 };
    return kbase_ioctl(ctx->fd, KBASE_IOCTL_FENCE_SIGNAL, &fs, "FENCE_SIGNAL");
}

int kbase_fence_wait(kbase_context_t *ctx, int32_t fd, int64_t timeout_ns)
{
    if (!ctx) return -EINVAL;
    struct kbase_fence_wait fw = { .fd = fd, .timeout_ns = timeout_ns, .result = 0, .reserved = 0 };
    int ret = kbase_ioctl(ctx->fd, KBASE_IOCTL_FENCE_WAIT, &fw, "FENCE_WAIT");
    return (ret == 0) ? fw.result : ret;
}

/* ---------------------------------------------------------------------------
 * Atom Stride Runtime Probe
 *
 * Tries to submit a dummy job with different atom strides to find
 * the one the kernel expects. Based on zenithblue-oss and JimVulkan approach.
 * --------------------------------------------------------------------------- */

static int try_submit_dummy(kbase_device_t *dev, size_t stride)
{
    /* Create temporary context for probe */
    kbase_context_t *ctx = kbase_context_create(dev, KBASE_CONTEXT_FLAG_COMPUTE);
    if (!ctx) return -1;

    /* Minimal dummy atom (48-byte baseline) */
    struct kbase_jd_atom_v0 atom = {
        .jc = 0,
        .atom_number = 1,
        .core_req = 0,
        .pre_dep = 0,
        .post_dep = 0,
        .type = KBASE_JD_ATOM_TYPE_SOFT_JOB,
        .flags = KBASE_JD_ATOM_FLAG_NONE,
        .payload = 0,
        .udata = 0,
        .priority = 0,
        .reserved = 0
    };

    struct kbase_job_submit submit = {
        .nr_atoms = 1,
        .atom_stride = (uint32_t)stride,
        .atoms = (uint64_t)(uintptr_t)&atom,
        .flags = 0,
        .reserved = 0
    };

    int ret = kbase_context_submit(ctx, &submit);
    kbase_context_destroy(ctx);
    return ret;
}

size_t kbase_probe_atom_stride(kbase_device_t *dev)
{
    /* Stride variants to probe (smallest first) */
    size_t strides[] = {48, 56, 64, 72};
    size_t num_strides = sizeof(strides) / sizeof(strides[0]);

    for (size_t i = 0; i < num_strides; i++) {
        if (try_submit_dummy(dev, strides[i]) == 0) {
            return strides[i];
        }
    }

    /* Default to 48 bytes baseline (LukeValen) if all fail */
    fprintf(stderr, "[kbase] WARNING: All atom strides failed, defaulting to 48 bytes\n");
    return 48;
}

/* ---------------------------------------------------------------------------
 * Mali-G76 Bifrost v7 Workarounds
 *
 * 1. GPU ID variant masking: Mali-G76 reports GPU ID 0x72110000 with variant 2
 *    in lower bits. PanVK model lookup expects variant 0. Mask to 0x72110000.
 * 2. Skip MEM_JIT_INIT: Returns ENOMEM on Bifrost. Use GROW_ON_GPF for
 *    tiler/varying/tess heaps instead.
 * 3. PAN_I_WANT_A_BROKEN_VULKAN_DRIVER=1: Bypass PanVK driver gate for arch=7.
 * 4. Atom stride: Probe at runtime (48/56/64/72 bytes).
 * --------------------------------------------------------------------------- */

int kbase_g76_apply_workarounds(kbase_device_t *dev)
{
    if (!dev || dev->workarounds_applied) return 0;

    /* Workaround 1: GPU ID variant masking */
    uint32_t gpu_id = dev->gpu_props.gpu_id;
    uint32_t base_id = gpu_id & 0xFFFF0000;  /* Keep major/minor, zero variant */
    if (gpu_id != base_id) {
        fprintf(stderr, "[kbase] GPU ID variant workaround: 0x%08X -> 0x%08X\n",
                gpu_id, base_id);
        dev->gpu_props.gpu_id = base_id;
    }

    /* Workaround 2: Set environment for PanVK driver gate bypass */
    /* PAN_I_WANT_A_BROKEN_VULKAN_DRIVER=1 allows Bifrost (arch=7) to proceed */
    setenv("PAN_I_WANT_A_BROKEN_VULKAN_DRIVER", "1", 1);

    /* Workaround 3: Verify GROW_ON_GPF feature is available */
    if (!(dev->gpu_props.gpu_features & KBASE_GPU_FEATURE_GROW_ON_GPF)) {
        fprintf(stderr, "[kbase] WARNING: GROW_ON_GPF not reported by kernel, "
                "tiler heap may fail\n");
    }

    dev->workarounds_applied = 1;
    fprintf(stderr, "[kbase] Mali-G76 Bifrost v7 workarounds applied\n");
    return 0;
}

/* ---------------------------------------------------------------------------
 * PanVK Integration Helpers
 * --------------------------------------------------------------------------- */

uint32_t kbase_get_gpu_id(kbase_device_t *dev)
{
    return dev ? dev->gpu_props.gpu_id : 0;
}

size_t kbase_get_atom_stride(kbase_device_t *dev)
{
    return dev ? dev->atom_stride : 48;
}

int kbase_has_grow_on_gpf(kbase_device_t *dev)
{
    return dev && (dev->gpu_props.gpu_features & KBASE_GPU_FEATURE_GROW_ON_GPF);
}

const char *kbase_get_version_string(kbase_device_t *dev)
{
    static char buf[64];
    if (!dev) return "unknown";
    snprintf(buf, sizeof(buf), "%u.%u.%u",
             dev->version.major, dev->version.minor, dev->version.patch);
    return buf;
}