#include "vfs.h"
#include "memory.h"
#include "string.h"
#include "serial.h"

static vfs_node_t file_table[MAX_FILES];
static size_t file_count = 0;

void vfs_init(void) {
    memset(file_table, 0, sizeof(file_table));
    file_count = 0;

    // Create system files
    const char *os_release = 
        "NAME=\"AdamOS\"\n"
        "VERSION=\"1.0.0-LTS (AI-Native)\"\n"
        "ID=\"adamos\"\n"
        "PRETTY_NAME=\"AdamOS 1.0 AI-Native Real-Time Operating System\"\n"
#ifdef __riscv
        "ARCH=\"riscv32\"\n"
#else
        "ARCH=\"x86_32\"\n"
#endif
        "AI_ENGINE=\"Adam-MicroTensor v1.0\"\n";
    vfs_create("/etc/os-release", (const uint8_t *)os_release, strlen(os_release), true);

    const char *adam_conf =
        "[kernel]\n"
        "boot_target=interactive_shell\n"
        "log_level=debug\n"
        "serial_mirror=enabled\n\n"
        "[ai]\n"
        "engine=MicroTensor\n"
        "default_temperature=0.7\n"
        "context_window=256\n"
        "max_tokens=64\n"
        "intent_classifier=enabled\n";
    vfs_create("/etc/adam.conf", (const uint8_t *)adam_conf, strlen(adam_conf), false);

    const char *knowledge_txt =
        "ADAM_OS_KNOWLEDGE_BASE\n"
        "- Name: AdamOS (Bare-Metal AI-Native Operating System)\n"
        "- Architecture: Monolithic Micro-Kernel with Embedded Tensor Processing Engine\n"
        "- CPU Support: x86 (32-bit) and RISC-V (RV32)\n"
        "- Memory Subsystem: Physical Frame Bitmap + Dynamic Heap Allocator\n"
        "- Drivers: VGA Text Mode, PS/2 Keyboard, PIT 8254 Timer, UART 16550 Serial, CMOS RTC\n"
        "- AI Capabilities: MicroTensor Matrix Core, Multi-Layer Perceptron Intent Classifier, Autoregressive Token Generator, Bare-Metal Neural Inference\n"
        "- Storage: RAMFS In-Memory Virtual File System\n";
    vfs_create("/data/knowledge.txt", (const uint8_t *)knowledge_txt, strlen(knowledge_txt), false);

    const char *model_info =
        "MODEL_NAME: Adam-Core-Small-v1\n"
        "ARCHITECTURE: Micro-MLP / Transformer Hybrid\n"
        "PARAMETERS: 32,768 weights (Embedded Float32)\n"
        "INPUT_DIM: 32\n"
        "HIDDEN_DIM: 64\n"
        "OUTPUT_DIM: 8 (Intent Classes) + Autoregressive Token Heads\n"
        "PRECISION: Float32 Bare-Metal Arithmetic\n";
    vfs_create("/models/adam_core.meta", (const uint8_t *)model_info, strlen(model_info), true);

    serial_printf("[VFS] Mounted in-memory RAMFS with %d system files.\n", file_count);
}

bool vfs_create(const char *path, const uint8_t *content, size_t size, bool readonly) {
    if (!path || file_count >= MAX_FILES) return false;

    // Check if file already exists
    for (size_t i = 0; i < file_count; i++) {
        if (strcmp(file_table[i].path, path) == 0) {
            return vfs_write(path, content, size);
        }
    }

    size_t alloc_cap = (size < 128) ? 128 : size + 64;
    uint8_t *buf = (uint8_t *)kmalloc(alloc_cap);
    if (!buf) return false;

    if (content && size > 0) {
        memcpy(buf, content, size);
    }
    buf[size] = '\0';

    vfs_node_t *node = &file_table[file_count];
    strncpy(node->path, path, MAX_FILENAME - 1);

    // Extract file basename
    const char *last_slash = strchr(path, '/');
    const char *cur = path;
    while ((cur = strstr(cur, "/")) != NULL) {
        last_slash = cur;
        cur++;
    }
    if (last_slash) {
        strncpy(node->name, last_slash + 1, MAX_FILENAME - 1);
    } else {
        strncpy(node->name, path, MAX_FILENAME - 1);
    }

    node->data = buf;
    node->size = size;
    node->capacity = alloc_cap;
    node->is_directory = false;
    node->is_readonly = readonly;

    file_count++;
    return true;
}

bool vfs_write(const char *path, const uint8_t *content, size_t size) {
    vfs_node_t *node = vfs_get_node(path);
    if (!node) return false;
    if (node->is_readonly) return false;

    if (size >= node->capacity) {
        size_t new_cap = size + 128;
        uint8_t *new_buf = (uint8_t *)krealloc(node->data, new_cap);
        if (!new_buf) return false;
        node->data = new_buf;
        node->capacity = new_cap;
    }

    if (content && size > 0) {
        memcpy(node->data, content, size);
    }
    node->data[size] = '\0';
    node->size = size;
    return true;
}

int vfs_read(const char *path, uint8_t *buffer, size_t max_size) {
    vfs_node_t *node = vfs_get_node(path);
    if (!node || !buffer || max_size == 0) return -1;

    size_t copy_len = (node->size < max_size) ? node->size : max_size - 1;
    memcpy(buffer, node->data, copy_len);
    buffer[copy_len] = '\0';
    return (int)copy_len;
}

bool vfs_delete(const char *path) {
    for (size_t i = 0; i < file_count; i++) {
        if (strcmp(file_table[i].path, path) == 0) {
            if (file_table[i].is_readonly) return false;

            if (file_table[i].data) {
                kfree(file_table[i].data);
            }

            for (size_t j = i; j < file_count - 1; j++) {
                file_table[j] = file_table[j + 1];
            }
            file_count--;
            return true;
        }
    }
    return false;
}

bool vfs_exists(const char *path) {
    return vfs_get_node(path) != NULL;
}

vfs_node_t *vfs_get_node(const char *path) {
    if (!path) return NULL;
    for (size_t i = 0; i < file_count; i++) {
        if (strcmp(file_table[i].path, path) == 0) {
            return &file_table[i];
        }
    }
    return NULL;
}

vfs_node_t *vfs_get_by_index(size_t index) {
    if (index >= file_count) return NULL;
    return &file_table[index];
}

size_t vfs_get_count(void) {
    return file_count;
}
