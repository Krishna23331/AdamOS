#ifndef AI_H
#define AI_H

#include "types.h"

#define AI_INPUT_DIM   32
#define AI_HIDDEN_DIM  64
#define AI_NUM_INTENTS 8

typedef enum {
    INTENT_GREETING      = 0,
    INTENT_SYSINFO       = 1,
    INTENT_HARDWARE      = 2,
    INTENT_MEMORY        = 3,
    INTENT_AI_INFO       = 4,
    INTENT_FILESYSTEM    = 5,
    INTENT_OPTIMIZATION  = 6,
    INTENT_GENERAL       = 7
} ai_intent_t;

typedef struct {
    size_t rows;
    size_t cols;
    float *data;
} tensor_t;

typedef struct {
    tensor_t W1;       // Input -> Hidden 1 (32 x 64)
    float    b1[AI_HIDDEN_DIM];
    tensor_t W2;       // Hidden 1 -> Output (64 x 8)
    float    b2[AI_NUM_INTENTS];
    size_t   param_count;
    bool     is_loaded;
} ai_model_t;

typedef struct {
    uint32_t benchmark_duration_ms;
    uint32_t operations_count;
    float    mflops;
    float    avg_inference_latency_ms;
} ai_bench_result_t;

void ai_init(void);
tensor_t *tensor_create(size_t rows, size_t cols);
void      tensor_free(tensor_t *t);
void      tensor_matmul(const tensor_t *a, const tensor_t *b, tensor_t *out);
void      tensor_add_bias(tensor_t *a, const float *bias);
void      tensor_relu(tensor_t *t);
void      tensor_gelu(tensor_t *t);
void      tensor_softmax(tensor_t *t, float temperature);

// Model operations
ai_intent_t ai_classify_intent(const char *query, float *confidence_out);
void        ai_generate_response(const char *query, char *out_response, size_t max_len);
void        ai_run_benchmark(ai_bench_result_t *result);
void        ai_train_demo(size_t epochs);
ai_model_t *ai_get_model(void);

#endif /* AI_H */
