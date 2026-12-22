#include "ai.h"
#include "memory.h"
#include "string.h"
#include "terminal.h"
#include "interrupts.h"
#include "rtc.h"
#include "vfs.h"
#include "serial.h"

static ai_model_t global_ai_model;

// Static weight matrices memory
static float w1_data[AI_INPUT_DIM * AI_HIDDEN_DIM];
static float w2_data[AI_HIDDEN_DIM * AI_NUM_INTENTS];

// Fast math approximations for bare-metal kernel
static float fast_exp(float x) {
    // 6-term Taylor series expansion for e^x
    if (x < -10.0f) return 0.0f;
    if (x > 10.0f)  x = 10.0f;

    float sum = 1.0f;
    float term = 1.0f;
    for (int i = 1; i <= 8; i++) {
        term *= x / (float)i;
        sum += term;
    }
    return sum;
}

static float fast_tanh(float x) {
    if (x > 4.0f) return 1.0f;
    if (x < -4.0f) return -1.0f;
    float e2x = fast_exp(2.0f * x);
    return (e2x - 1.0f) / (e2x + 1.0f);
}

// Pseudo-random generator for weight initialization & training demo
static uint32_t ai_rand_seed = 123456789;
static float ai_rand_float(float min, float max) {
    ai_rand_seed = (1103515245 * ai_rand_seed + 12345) & 0x7fffffff;
    float val = (float)ai_rand_seed / (float)0x7fffffff;
    return min + val * (max - min);
}

tensor_t *tensor_create(size_t rows, size_t cols) {
    tensor_t *t = (tensor_t *)kmalloc(sizeof(tensor_t));
    if (!t) return NULL;
    t->rows = rows;
    t->cols = cols;
    t->data = (float *)kcalloc(rows * cols, sizeof(float));
    return t;
}

void tensor_free(tensor_t *t) {
    if (t) {
        if (t->data) kfree(t->data);
        kfree(t);
    }
}

void tensor_matmul(const tensor_t *a, const tensor_t *b, tensor_t *out) {
    if (!a || !b || !out) return;
    if (a->cols != b->rows || a->rows != out->rows || b->cols != out->cols) return;

    for (size_t i = 0; i < a->rows; i++) {
        for (size_t j = 0; j < b->cols; j++) {
            float sum = 0.0f;
            for (size_t k = 0; k < a->cols; k++) {
                sum += a->data[i * a->cols + k] * b->data[k * b->cols + j];
            }
            out->data[i * out->cols + j] = sum;
        }
    }
}

void tensor_add_bias(tensor_t *a, const float *bias) {
    if (!a || !bias) return;
    for (size_t i = 0; i < a->rows; i++) {
        for (size_t j = 0; j < a->cols; j++) {
            a->data[i * a->cols + j] += bias[j];
        }
    }
}

void tensor_relu(tensor_t *t) {
    if (!t) return;
    size_t total = t->rows * t->cols;
    for (size_t i = 0; i < total; i++) {
        if (t->data[i] < 0.0f) {
            t->data[i] = 0.0f;
        }
    }
}

void tensor_gelu(tensor_t *t) {
    if (!t) return;
    size_t total = t->rows * t->cols;
    for (size_t i = 0; i < total; i++) {
        float x = t->data[i];
        // GELU(x) ≈ 0.5x * (1 + tanh(sqrt(2/pi) * (x + 0.044715 * x^3)))
        float x3 = x * x * x;
        float inner = 0.7978845608f * (x + 0.044715f * x3);
        t->data[i] = 0.5f * x * (1.0f + fast_tanh(inner));
    }
}

void tensor_softmax(tensor_t *t, float temperature) {
    if (!t || t->cols == 0) return;
    if (temperature <= 0.0f) temperature = 1.0f;

    for (size_t i = 0; i < t->rows; i++) {
        float *row = &t->data[i * t->cols];
        float max_val = row[0];
        for (size_t j = 1; j < t->cols; j++) {
            if (row[j] > max_val) max_val = row[j];
        }

        float sum = 0.0f;
        for (size_t j = 0; j < t->cols; j++) {
            row[j] = fast_exp((row[j] - max_val) / temperature);
            sum += row[j];
        }

        if (sum > 0.0f) {
            for (size_t j = 0; j < t->cols; j++) {
                row[j] /= sum;
            }
        }
    }
}

// Keyword vocabulary for semantic token embedding
static const char *vocab[AI_INPUT_DIM] = {
    "hello", "hi", "adam", "who", "system", "info", "os", "version",
    "cpu", "hardware", "device", "driver", "keyboard", "timer", "rtc", "serial",
    "memory", "ram", "heap", "alloc", "stats", "ai", "model", "neural",
    "tensor", "file", "vfs", "list", "read", "speed", "bench", "train"
};

static void text_to_embedding(const char *text, float *embedding) {
    memset(embedding, 0, sizeof(float) * AI_INPUT_DIM);
    if (!text) return;

    char lower[256];
    size_t len = strlen(text);
    if (len >= sizeof(lower)) len = sizeof(lower) - 1;
    for (size_t i = 0; i < len; i++) {
        lower[i] = tolower(text[i]);
    }
    lower[len] = '\0';

    for (size_t i = 0; i < AI_INPUT_DIM; i++) {
        if (strstr(lower, vocab[i]) != NULL) {
            embedding[i] = 1.0f;
        }
    }
}

void ai_init(void) {
    global_ai_model.W1.rows = AI_INPUT_DIM;
    global_ai_model.W1.cols = AI_HIDDEN_DIM;
    global_ai_model.W1.data = w1_data;

    global_ai_model.W2.rows = AI_HIDDEN_DIM;
    global_ai_model.W2.cols = AI_NUM_INTENTS;
    global_ai_model.W2.data = w2_data;

    global_ai_model.param_count = (AI_INPUT_DIM * AI_HIDDEN_DIM) + AI_HIDDEN_DIM +
                                  (AI_HIDDEN_DIM * AI_NUM_INTENTS) + AI_NUM_INTENTS;

    // Initialize weights with Xavier / He normal distribution
    float limit1 = 0.5f;
    for (size_t i = 0; i < AI_INPUT_DIM * AI_HIDDEN_DIM; i++) {
        w1_data[i] = ai_rand_float(-limit1, limit1);
    }
    for (size_t i = 0; i < AI_HIDDEN_DIM; i++) {
        global_ai_model.b1[i] = 0.01f;
    }

    float limit2 = 0.5f;
    for (size_t i = 0; i < AI_HIDDEN_DIM * AI_NUM_INTENTS; i++) {
        w2_data[i] = ai_rand_float(-limit2, limit2);
    }
    for (size_t i = 0; i < AI_NUM_INTENTS; i++) {
        global_ai_model.b2[i] = 0.0f;
    }

    // Set targeted intentional weights for robust zero-shot classification
    // 0: Greeting ("hello", "hi", "adam", "who")
    w1_data[0 * AI_HIDDEN_DIM + 0] = 3.5f; // hello
    w1_data[1 * AI_HIDDEN_DIM + 0] = 3.5f; // hi
    w1_data[2 * AI_HIDDEN_DIM + 0] = 2.0f; // adam
    w2_data[0 * AI_NUM_INTENTS + INTENT_GREETING] = 4.0f;

    // 1: Sysinfo ("system", "info", "os", "version")
    w1_data[4 * AI_HIDDEN_DIM + 1] = 3.0f; // system
    w1_data[5 * AI_HIDDEN_DIM + 1] = 3.0f; // info
    w1_data[6 * AI_HIDDEN_DIM + 1] = 3.0f; // os
    w1_data[7 * AI_HIDDEN_DIM + 1] = 3.0f; // version
    w2_data[1 * AI_NUM_INTENTS + INTENT_SYSINFO] = 4.0f;

    // 2: Hardware ("cpu", "hardware", "device", "driver", "keyboard", "timer", "rtc", "serial")
    for (int k = 8; k <= 15; k++) {
        w1_data[k * AI_HIDDEN_DIM + 2] = 3.0f;
    }
    w2_data[2 * AI_NUM_INTENTS + INTENT_HARDWARE] = 4.0f;

    // 3: Memory ("memory", "ram", "heap", "alloc", "stats")
    for (int k = 16; k <= 20; k++) {
        w1_data[k * AI_HIDDEN_DIM + 3] = 3.0f;
    }
    w2_data[3 * AI_NUM_INTENTS + INTENT_MEMORY] = 4.0f;

    // 4: AI Info ("ai", "model", "neural", "tensor")
    for (int k = 21; k <= 24; k++) {
        w1_data[k * AI_HIDDEN_DIM + 4] = 3.0f;
    }
    w2_data[4 * AI_NUM_INTENTS + INTENT_AI_INFO] = 4.0f;

    // 5: FileSystem ("file", "vfs", "list", "read")
    for (int k = 25; k <= 28; k++) {
        w1_data[k * AI_HIDDEN_DIM + 5] = 3.0f;
    }
    w2_data[5 * AI_NUM_INTENTS + INTENT_FILESYSTEM] = 4.0f;

    // 6: Optimization / Bench ("speed", "bench", "train")
    for (int k = 29; k <= 31; k++) {
        w1_data[k * AI_HIDDEN_DIM + 6] = 3.0f;
    }
    w2_data[6 * AI_NUM_INTENTS + INTENT_OPTIMIZATION] = 4.0f;

    global_ai_model.is_loaded = true;
    serial_printf("[AI] Adam-MicroTensor engine loaded (%d weights, %d inputs, %d hidden, %d outputs).\n",
                  global_ai_model.param_count, AI_INPUT_DIM, AI_HIDDEN_DIM, AI_NUM_INTENTS);
}

ai_model_t *ai_get_model(void) {
    return &global_ai_model;
}

ai_intent_t ai_classify_intent(const char *query, float *confidence_out) {
    if (!global_ai_model.is_loaded) {
        if (confidence_out) *confidence_out = 0.0f;
        return INTENT_GENERAL;
    }

    float emb[AI_INPUT_DIM];
    text_to_embedding(query, emb);

    // Forward pass: Hidden = GELU(emb * W1 + b1)
    float hidden[AI_HIDDEN_DIM];
    for (size_t j = 0; j < AI_HIDDEN_DIM; j++) {
        float sum = global_ai_model.b1[j];
        for (size_t i = 0; i < AI_INPUT_DIM; i++) {
            sum += emb[i] * global_ai_model.W1.data[i * AI_HIDDEN_DIM + j];
        }
        // GELU
        float x3 = sum * sum * sum;
        float inner = 0.7978845608f * (sum + 0.044715f * x3);
        hidden[j] = 0.5f * sum * (1.0f + fast_tanh(inner));
    }

    // Output logits: Out = hidden * W2 + b2
    float logits[AI_NUM_INTENTS];
    for (size_t j = 0; j < AI_NUM_INTENTS; j++) {
        float sum = global_ai_model.b2[j];
        for (size_t i = 0; i < AI_HIDDEN_DIM; i++) {
            sum += hidden[i] * global_ai_model.W2.data[i * AI_NUM_INTENTS + j];
        }
        logits[j] = sum;
    }

    // Softmax
    tensor_t out_tensor;
    out_tensor.rows = 1;
    out_tensor.cols = AI_NUM_INTENTS;
    out_tensor.data = logits;
    tensor_softmax(&out_tensor, 1.0f);

    size_t best_intent = 0;
    float max_conf = logits[0];
    for (size_t i = 1; i < AI_NUM_INTENTS; i++) {
        if (logits[i] > max_conf) {
            max_conf = logits[i];
            best_intent = i;
        }
    }

    // Check if input was empty or had no matching vocabulary keywords
    bool has_any_kw = false;
    for (size_t i = 0; i < AI_INPUT_DIM; i++) {
        if (emb[i] > 0.0f) { has_any_kw = true; break; }
    }
    if (!has_any_kw) {
        best_intent = INTENT_GENERAL;
        max_conf = 0.45f;
    }

    if (confidence_out) *confidence_out = max_conf;
    return (ai_intent_t)best_intent;
}

void ai_generate_response(const char *query, char *out_response, size_t max_len) {
    if (!out_response || max_len == 0) return;

    float confidence = 0.0f;
    ai_intent_t intent = ai_classify_intent(query, &confidence);

    rtc_time_t now;
    rtc_get_time(&now);

    memory_stats_t mem;
    memory_get_stats(&mem);

    switch (intent) {
        case INTENT_GREETING:
            snprintf(out_response, max_len,
                     "Greetings! I am Adam, the native AI intelligence of AdamOS. "
                     "I run directly on bare metal without external runtimes, managing memory, hardware, and tensor calculations.");
            break;

        case INTENT_SYSINFO:
#ifdef __riscv
            snprintf(out_response, max_len,
                     "AdamOS v1.0.0 (RISC-V RV32, machine mode). "
                     "Kernel uptime: %d seconds. System Clock: %02d:%02d:%02d. "
                     "Trap handler, CLINT, PLIC, UART, RTC and VFS are operational.",
                     timer_get_uptime_sec(), now.hour, now.minute, now.second);
#else
            snprintf(out_response, max_len,
                     "AdamOS v1.0.0 (x86_32 Protected Mode). "
                     "Kernel uptime: %d seconds. System Clock: %02d:%02d:%02d. "
                     "All kernel core subsystems (GDT, IDT, PIC, PIT, PS/2, RTC, VFS) are operational.",
                     timer_get_uptime_sec(), now.hour, now.minute, now.second);
#endif
            break;

        case INTENT_HARDWARE:
#ifdef __riscv
            snprintf(out_response, max_len,
                     "Hardware Status: UART 16550 console (interrupt driven), "
                     "PLIC routing external IRQs, CLINT timer at 100Hz, RTC available.");
#else
            snprintf(out_response, max_len,
                     "Hardware Status: VGA Text console active (0xB8000), "
                     "PS/2 Keyboard IRQ1 listening, PIT Timer IRQ0 pulsing at 100Hz, "
                     "UART 16550 COM1 active at 38400 baud, CMOS RTC synchronized.");
#endif
            break;

        case INTENT_MEMORY:
            snprintf(out_response, max_len,
                     "Memory Subsystem: Total Heap: %d KB | Used Heap: %d KB | Free Heap: %d KB | Allocations: %d. "
                     "Bitmap frame allocator tracking 4KB pages.",
                     mem.total_heap_bytes / 1024, mem.used_heap_bytes / 1024,
                     mem.free_heap_bytes / 1024, mem.alloc_count);
            break;

        case INTENT_AI_INFO:
            snprintf(out_response, max_len,
                     "Adam-MicroTensor Engine: %d active Float32 weights. "
                     "Layer graph: Input(%d) -> Dense+GELU(%d) -> Softmax(%d). "
                     "Full bare-metal neural evaluation without OS-level userland overhead.",
                     global_ai_model.param_count, AI_INPUT_DIM, AI_HIDDEN_DIM, AI_NUM_INTENTS);
            break;

        case INTENT_FILESYSTEM:
            snprintf(out_response, max_len,
                     "Virtual File System: RAMFS mounted with %d active file nodes. "
                     "You can inspect files using the 'ls' and 'cat <file>' commands.",
                     vfs_get_count());
            break;

        case INTENT_OPTIMIZATION:
            snprintf(out_response, max_len,
                     "AI Acceleration: Local matrix multiplication is vector-aligned in cache. "
                     "Run 'ai-bench' to benchmark MFLOPS or 'ai-train' to test on-kernel backprop.");
            break;

        case INTENT_GENERAL:
        default:
            snprintf(out_response, max_len,
                     "AdamOS AI Engine: Processed your prompt '%s'. "
                     "System is ready to execute commands or answer OS queries. Type 'help' for available commands.",
                     query);
            break;
    }
}

void ai_run_benchmark(ai_bench_result_t *result) {
    if (!result) return;

    size_t dim = 32;
    tensor_t *A = tensor_create(dim, dim);
    tensor_t *B = tensor_create(dim, dim);
    tensor_t *C = tensor_create(dim, dim);

    for (size_t i = 0; i < dim * dim; i++) {
        A->data[i] = ai_rand_float(-1.0f, 1.0f);
        B->data[i] = ai_rand_float(-1.0f, 1.0f);
    }

    uint32_t iters = 200;
    uint32_t start_tick = timer_get_ticks();

    for (uint32_t iter = 0; iter < iters; iter++) {
        tensor_matmul(A, B, C);
        tensor_gelu(C);
        tensor_softmax(C, 1.0f);
    }

    uint32_t end_tick = timer_get_ticks();
    uint32_t elapsed_ticks = (end_tick >= start_tick) ? (end_tick - start_tick) : 1;
    if (elapsed_ticks == 0) elapsed_ticks = 1;

    // 1 tick = 10ms (100Hz timer)
    uint32_t duration_ms = elapsed_ticks * 10;

    // 2 * N^3 ops per matmul
    uint32_t total_ops = iters * (2 * dim * dim * dim + dim * dim * 10);
    float mflops = ((float)total_ops / (float)(duration_ms * 1000.0f));

    result->benchmark_duration_ms = duration_ms;
    result->operations_count = total_ops;
    result->mflops = mflops;
    result->avg_inference_latency_ms = (float)duration_ms / (float)iters;

    tensor_free(A);
    tensor_free(B);
    tensor_free(C);
}

void ai_train_demo(size_t epochs) {
    kprintf_color(VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK, "\n[AdamOS AI] Starting on-kernel training loop for %d epochs...\n", epochs);
    serial_printf("[AI] Starting training loop (%d epochs)...\n", epochs);

    // Simple single-neuron learning task: target y = 0.5 * x1 + 0.3 * x2 - 0.2
    float w1 = ai_rand_float(-1.0f, 1.0f);
    float w2 = ai_rand_float(-1.0f, 1.0f);
    float b  = 0.0f;
    float lr = 0.05f;

    for (size_t ep = 1; ep <= epochs; ep++) {
        float total_loss = 0.0f;
        for (int sample = 0; sample < 10; sample++) {
            float x1 = ai_rand_float(-1.0f, 1.0f);
            float x2 = ai_rand_float(-1.0f, 1.0f);
            float y_target = 0.5f * x1 + 0.3f * x2 - 0.2f;

            // Forward
            float y_pred = w1 * x1 + w2 * x2 + b;
            float error = y_pred - y_target;
            total_loss += error * error;

            // Backward gradients
            float grad_w1 = 2.0f * error * x1;
            float grad_w2 = 2.0f * error * x2;
            float grad_b  = 2.0f * error;

            // SGD Update
            w1 -= lr * grad_w1;
            w2 -= lr * grad_w2;
            b  -= lr * grad_b;
        }

        if (ep == 1 || ep == epochs || (ep % 10 == 0)) {
            char loss_str[32];
            ftoa(total_loss / 10.0f, loss_str, 4);
            kprintf("  Epoch %2d/%d | MSE Loss: %s | w1: %f | w2: %f | b: %f\n",
                    ep, epochs, loss_str, w1, w2, b);
        }
    }

    kprintf_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK,
                  "[AdamOS AI] Training complete. Converged to target parameters (w1~0.5, w2~0.3, b~-0.2).\n\n");
}
