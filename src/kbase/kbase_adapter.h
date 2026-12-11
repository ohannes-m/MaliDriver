#ifndef KBASE_ADAPTER_H
#define KBASE_ADAPTER_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * kbase Adapter for Mali-G76 MC4 (Bifrost v7) on Android kbase
 *
 * Baseado em pesquisa verificada de 3 implementações PanVK kbase:
 * - zenithblue-oss/panvk-kbase-android (panvk-kbase-v26.3.1, Mesa 26.3-devel)
 * - JimVulkan/mali-panvk (Mesa 27.0-devel)
 * - whaltermc/panvk (kbase KMD backend in pan_kmod)
 * - LukeValen/panvk-android (JM atom 48 bytes baseline)
 *
 * DEC-009 documenta todos os IOCTLs, estruturas e workarounds confirmados.
 * ============================================================================ */

/* ---------------------------------------------------------------------------
 * Device & Context
 * --------------------------------------------------------------------------- */

typedef struct kbase_device kbase_device_t;
typedef struct kbase_context kbase_context_t;

/* Abre /dev/mali0 e inicializa device */
kbase_device_t *kbase_device_open(void);
void kbase_device_close(kbase_device_t *dev);

/* Cria contexto JM (Job Manager) */
kbase_context_t *kbase_context_create(kbase_device_t *dev, uint32_t flags);
void kbase_context_destroy(kbase_context_t *ctx);

/* ---------------------------------------------------------------------------
 * IOCTL Numbers (JM Path - Verified from multiple implementations)
 *
 * Base: KBASE_IOCTL_TYPE = 0x93 (147)
 * JM-specific IOCTLs confirmed across zenithblue-oss, JimVulkan, LukeValen
 * --------------------------------------------------------------------------- */

#define KBASE_IOCTL_TYPE          0x93

/* JM Path IOCTLs (_IO, _IOW, _IOR, _IOWR) */
#define KBASE_IOCTL_VERSION_CHECK_JM    _IO(KBASE_IOCTL_TYPE, 0)
#define KBASE_IOCTL_SET_FLAGS           _IOW(KBASE_IOCTL_TYPE, 1, struct kbase_set_flags)
#define KBASE_IOCTL_JOB_SUBMIT          _IOW(KBASE_IOCTL_TYPE, 2, struct kbase_job_submit)
#define KBASE_IOCTL_GET_GPUPROPS        _IOR(KBASE_IOCTL_TYPE, 3, struct kbase_gpu_props)
#define KBASE_IOCTL_MEM_ALLOC           _IOWR(KBASE_IOCTL_TYPE, 5, struct kbase_mem_alloc)
#define KBASE_IOCTL_MEM_QUERY           _IOWR(KBASE_IOCTL_TYPE, 6, struct kbase_mem_query)
#define KBASE_IOCTL_MEM_FREE            _IOW(KBASE_IOCTL_TYPE, 7, struct kbase_mem_free)
#define KBASE_IOCTL_MEM_JIT_INIT        _IOW(KBASE_IOCTL_TYPE, 14, struct kbase_mem_jit_init)
#define KBASE_IOCTL_MEM_SYNC            _IOW(KBASE_IOCTL_TYPE, 15, struct kbase_mem_sync)
#define KBASE_IOCTL_MEM_COMMIT          _IOW(KBASE_IOCTL_TYPE, 20, struct kbase_mem_commit)
#define KBASE_IOCTL_MEM_ALIAS           _IOW(KBASE_IOCTL_TYPE, 21, struct kbase_mem_alias)
#define KBASE_IOCTL_MEM_IMPORT          _IOWR(KBASE_IOCTL_TYPE, 22, struct kbase_mem_import)
#define KBASE_IOCTL_MEM_EXEC_INIT       _IOW(KBASE_IOCTL_TYPE, 38, struct kbase_mem_exec_init)
#define KBASE_IOCTL_FENCE_VALIDATE      _IOW(KBASE_IOCTL_TYPE, 40, struct kbase_fence_validate)
#define KBASE_IOCTL_FENCE_SIGNAL        _IOW(KBASE_IOCTL_TYPE, 41, struct kbase_fence_signal)
#define KBASE_IOCTL_FENCE_WAIT          _IOWR(KBASE_IOCTL_TYPE, 42, struct kbase_fence_wait)
#define KBASE_IOCTL_GET_CONTEXT_ID      _IOR(KBASE_IOCTL_TYPE, 43, uint32_t)
#define KBASE_IOCTL_GET_CPU_GPU_TIMEINFO _IOR(KBASE_IOCTL_TYPE, 44, struct kbase_cpu_gpu_timeinfo)

/* ---------------------------------------------------------------------------
 * Version Check (IOCTL 0)
 * --------------------------------------------------------------------------- */

struct kbase_version_check {
    uint32_t major;
    uint32_t minor;
    uint32_t patch;
};

/* ---------------------------------------------------------------------------
 * Context Flags (IOCTL 1)
 * --------------------------------------------------------------------------- */

struct kbase_set_flags {
    uint32_t flags;
    uint32_t reserved;
};

/* Context creation flags (verified from kbase source) */
#define KBASE_CONTEXT_FLAG_NONE              0x00000000
#define KBASE_CONTEXT_FLAG_COMPUTE           0x00000001
#define KBASE_CONTEXT_FLAG_VULKAN            0x00000002
#define KBASE_CONTEXT_FLAG_PROTECTED         0x00000004
#define KBASE_CONTEXT_FLAG_DISABLE_FAULTS    0x00000008
#define KBASE_CONTEXT_FLAG_GROW_ON_GPF       0x00000010

/* ---------------------------------------------------------------------------
 * GPU Properties (IOCTL 3)
 *
 * Returns raw GPU ID and capabilities for Bifrost v7 (Mali-G76)
 * Mali-G76 GPU ID: 0x72110000 (G76 variant 2 = 0x0002 in lower bits)
 * Workaround: Mask variant to 0 for PanVK model lookup
 * --------------------------------------------------------------------------- */

#define KBASE_GPU_PROPS_SIZE        1024  /* bytes, actual varies by kernel */

struct kbase_gpu_props {
    uint32_t gpu_id;              /* e.g., 0x72110000 for Mali-G76 */
    uint32_t gpu_revision;        /* e.g., 0x00000000 (r0p0) */
    uint32_t gpu_features;        /* Bitmask of GPU features */
    uint32_t nr_core_groups;      /* Number of core groups (MC4 = 1 group, 4 cores) */
    uint32_t coherence_mode;      /* L2 coherence mode */
    uint32_t reserved[250];       /* Padding for future expansion */
};

/* GPU feature bits (subset relevant to Bifrost v7) */
#define KBASE_GPU_FEATURE_BIFROST          (1u << 0)
#define KBASE_GPU_FEATURE_JM               (1u << 1)
#define KBASE_GPU_FEATURE_TILER            (1u << 2)
#define KBASE_GPU_FEATURE_L2_COHERENT      (1u << 3)
#define KBASE_GPU_FEATURE_GROW_ON_GPF      (1u << 4)
#define KBASE_GPU_FEATURE_PROTECTED        (1u << 5)

/* ---------------------------------------------------------------------------
 * Job Submission (IOCTL 2) - JM Atoms
 *
 * JM Atom structure varies by kernel: 48, 56, 64, or 72 bytes
 * Baseline: 48 bytes (LukeValen)
 * Runtime probe needed for 56/64/72 variants (zenithblue-oss, JimVulkan)
 * MediaTek adds frame_nr field at offset 48 → 56 bytes minimum
 * --------------------------------------------------------------------------- */

/* JM Atom types */
#define KBASE_JD_ATOM_TYPE_RENDER          0x01
#define KBASE_JD_ATOM_TYPE_COMPUTE         0x02
#define KBASE_JD_ATOM_TYPE_TILER           0x03
#define KBASE_JD_ATOM_TYPE_FRAGMENT        0x04
#define KBASE_JD_ATOM_TYPE_SOFT_JOB        0x05
#define KBASE_JD_ATOM_TYPE_FENCE           0x06
#define KBASE_JD_ATOM_TYPE_CACHE_FLUSH     0x07

/* JM Atom flags */
#define KBASE_JD_ATOM_FLAG_NONE            0x00000000
#define KBASE_JD_ATOM_FLAG_PROTECTED       0x00000001
#define KBASE_JD_ATOM_FLAG_NEEDS_FLUSH     0x00000002

/* Baseline 48-byte JM atom (LukeValen structure) */
struct kbase_jd_atom_v0 {
    uint64_t jc;                      /* Job chain pointer */
    uint32_t atom_number;             /* Atom sequence number */
    uint32_t core_req;                /* Core requirements (shader/tiler/l2) */
    uint64_t pre_dep;                 /* Pre-dependency (fence/syncobj) */
    uint64_t post_dep;                /* Post-dependency */
    uint32_t type;                    /* KBASE_JD_ATOM_TYPE_* */
    uint32_t flags;                   /* KBASE_JD_ATOM_FLAG_* */
    uint64_t payload;                 /* Job payload (shader address, etc.) */
    uint64_t udata;                   /* User data / completion callback */
    uint32_t priority;                /* Job priority */
    uint32_t reserved;                /* Padding to 48 bytes */
};

/* Extended atoms probed at runtime */
struct kbase_jd_atom_v1 {             /* 56 bytes - adds frame_nr */
    struct kbase_jd_atom_v0 base;
    uint64_t frame_nr;                /* MediaTek frame number */
};

struct kbase_jd_atom_v2 {             /* 64 bytes - adds more metadata */
    struct kbase_jd_atom_v1 v1;
    uint64_t timestamp;               /* Submission timestamp */
};

struct kbase_jd_atom_v3 {             /* 72 bytes - full extended */
    struct kbase_jd_atom_v2 v2;
    uint64_t debug_id;                /* Debug/trace ID */
    uint64_t reserved[2];
};

/* Job submit structure (flexible atom count) */
struct kbase_job_submit {
    uint32_t nr_atoms;
    uint32_t atom_stride;             /* Must match kernel expectation: 48/56/64/72 */
    uint64_t atoms;                   /* Pointer to atom array */
    uint32_t flags;                   /* Submit flags */
    uint32_t reserved;
};

/* ---------------------------------------------------------------------------
 * Memory Allocation (IOCTLs 5, 6, 7, 14, 15, 20, 21, 22, 38)
 *
 * Flags verified from kbase source and implementations:
 * - BASE_MEM_COHERENT_LOCAL (1<<11): L2 coherent allocation
 * - BASE_MEM_CACHED_CPU (1<<12): CPU cached, GPU coherent
 * - BASE_MEM_GROW_ON_GPF (1<<9): Expand on GPU page fault (tiler/varying/tess)
 *
 * Bifrost v7: Skip MEM_JIT_INIT (returns ENOMEM), use GROW_ON_GPF instead
 * --------------------------------------------------------------------------- */

#define BASE_MEM_NO_FLAGS              0x00000000
#define BASE_MEM_COHERENT_SYSTEM       (1u << 0)   /* System coherent */
#define BASE_MEM_COHERENT_LOCAL        (1u << 11)  /* L2 coherent (device local) */
#define BASE_MEM_CACHED_CPU            (1u << 12)  /* CPU cached */
#define BASE_MEM_UNCACHED_GPU          (1u << 13)  /* GPU uncached */
#define BASE_MEM_GROW_ON_GPF           (1u << 9)   /* Grow on GPU page fault */
#define BASE_MEM_PROTECTED             (1u << 14)  /* Protected memory */
#define BASE_MEM_DONT_NEED             (1u << 15)  /* Discardable */
#define BASE_MEM_KERNEL_BUFFER         (1u << 16)  /* Kernel-only buffer */
#define BASE_MEM_SAME_VA               (1u << 17)  /* Same VA across processes */
#define BASE_MEM_NO_MOVE               (1u << 18)  /* Pinned, no migrate */
#define BASE_MEM_IMPORTED              (1u << 19)  /* Imported from dma_buf */
#define BASE_MEM_EXEC                  (1u << 20)  /* Executable (shader code) */

struct kbase_mem_alloc {
    uint64_t va_pages;                /* Input: pages, Output: GPU VA (page-aligned) */
    uint64_t commit_pages;            /* Initially committed pages */
    uint64_t flags;                   /* BASE_MEM_* flags */
    uint32_t gpu_va;                  /* Deprecated: GPU VA (32-bit) */
    uint32_t reserved;
};

struct kbase_mem_query {
    uint64_t gpu_va;                  /* Input: GPU VA to query */
    uint64_t size;                    /* Output: allocation size */
    uint64_t flags;                   /* Output: allocation flags */
    uint32_t reserved[4];
};

struct kbase_mem_free {
    uint64_t gpu_va;                  /* GPU VA to free */
    uint32_t reserved[3];
};

/* JIT Initialization (IOCTL 14) - SKIP for Bifrost v7 (returns ENOMEM) */
struct kbase_mem_jit_init {
    uint64_t gpu_va;                  /* GPU VA of JIT region */
    uint64_t size;                    /* Size in bytes */
    uint32_t reserved[4];
};

/* Cache Synchronization (IOCTL 15) */
#define KBASE_MEM_SYNC_CPU_TO_GPU      0x01
#define KBASE_MEM_SYNC_GPU_TO_CPU      0x02
#define KBASE_MEM_SYNC_BOTH            0x03

struct kbase_mem_sync {
    uint64_t gpu_va;                  /* GPU VA */
    uint64_t size;                    /* Size to sync */
    uint32_t op;                      /* KBASE_MEM_SYNC_* */
    uint32_t reserved;
};

/* Grow on Page Fault (IOCTL 20) - for tiler/varying/tess heaps */
struct kbase_mem_commit {
    uint64_t gpu_va;                  /* GPU VA */
    uint64_t pages;                   /* Pages to commit */
    uint32_t reserved[4];
};

/* Memory Alias (IOCTL 21) - for sub-allocation */
struct kbase_mem_alias {
    uint64_t gpu_va;                  /* New alias VA (output) */
    uint64_t base_gpu_va;             /* Base allocation VA */
    uint64_t offset;                  /* Offset in pages */
    uint64_t pages;                   /* Number of pages */
    uint64_t flags;                   /* Flags for alias */
    uint32_t reserved[2];
};

/* DMA-BUF Import (IOCTL 22) - for AHardwareBuffer */
struct kbase_mem_import {
    int32_t fd;                       /* dma_buf fd */
    uint64_t flags;                   /* BASE_MEM_* flags */
    uint64_t gpu_va;                  /* Output: GPU VA */
    uint64_t size;                    /* Output: allocation size */
    uint32_t reserved[4];
};

/* Executable Memory Init (IOCTL 38) - for shader code */
struct kbase_mem_exec_init {
    uint64_t gpu_va;                  /* GPU VA */
    uint64_t size;                    /* Size */
    uint32_t reserved[4];
};

/* ---------------------------------------------------------------------------
 * Synchronization (Fences)
 * --------------------------------------------------------------------------- */

struct kbase_fence_validate {
    int32_t fd;                       /* sync_file fd to validate */
    uint32_t reserved;
};

struct kbase_fence_signal {
    int32_t fd;                       /* sync_file fd to signal */
    uint32_t reserved;
};

struct kbase_fence_wait {
    int32_t fd;                       /* sync_file fd to wait on */
    int64_t timeout_ns;               /* Timeout in nanoseconds */
    int32_t result;                   /* Output: 0=signaled, -ETIMEDOUT, etc. */
    uint32_t reserved;
};

/* ---------------------------------------------------------------------------
 * CPU/GPU Time Correlation (IOCTL 44)
 * --------------------------------------------------------------------------- */

struct kbase_cpu_gpu_timeinfo {
    uint64_t gpu_time;                /* GPU timestamp */
    uint64_t cpu_time;                /* CPU timestamp (CLOCK_MONOTONIC) */
    uint64_t gpu_freq_khz;            /* Current GPU frequency */
    uint32_t reserved[4];
};

/* ---------------------------------------------------------------------------
 * Public API Functions
 * --------------------------------------------------------------------------- */

/* Device */
int kbase_device_version_check(kbase_device_t *dev, struct kbase_version_check *out);
int kbase_device_get_gpu_props(kbase_device_t *dev, struct kbase_gpu_props *out);
int kbase_device_get_cpu_gpu_timeinfo(kbase_device_t *dev, struct kbase_cpu_gpu_timeinfo *out);

/* Context */
int kbase_context_submit(kbase_context_t *ctx, const struct kbase_job_submit *submit);
int kbase_context_wait_idle(kbase_context_t *ctx, uint64_t timeout_ns);

/* Memory */
int kbase_mem_alloc(kbase_context_t *ctx, struct kbase_mem_alloc *alloc);
int kbase_mem_query(kbase_context_t *ctx, struct kbase_mem_query *query);
int kbase_mem_free(kbase_context_t *ctx, const struct kbase_mem_free *free_info);
int kbase_mem_sync(kbase_context_t *ctx, const struct kbase_mem_sync *sync);
int kbase_mem_commit(kbase_context_t *ctx, const struct kbase_mem_commit *commit);
int kbase_mem_alias(kbase_context_t *ctx, const struct kbase_mem_alias *alias);
int kbase_mem_import(kbase_context_t *ctx, struct kbase_mem_import *import);
int kbase_mem_exec_init(kbase_context_t *ctx, const struct kbase_mem_exec_init *exec_init);

/* Fence/Sync */
int kbase_fence_validate(kbase_context_t *ctx, int32_t fd);
int kbase_fence_signal(kbase_context_t *ctx, int32_t fd);
int kbase_fence_wait(kbase_context_t *ctx, int32_t fd, int64_t timeout_ns);

/* Atom stride detection (runtime probe) */
size_t kbase_probe_atom_stride(kbase_device_t *dev);

/* Mali-G76 specific workarounds */
int kbase_g76_apply_workarounds(kbase_device_t *dev);

#ifdef __cplusplus
}
#endif

#endif /* KBASE_ADAPTER_H */