#ifndef NN_H
#define NN_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define NN_INPUT_BUCKETS  512
#define NN_HIDDEN_DIM     128
#define NN_MAX_INTENTS    32
#define NN_MAX_INTENT_LEN 32

typedef struct {
    int num_intents;
    char intent_names[NN_MAX_INTENTS][NN_MAX_INTENT_LEN];
    // Weights: W1 is [NN_INPUT_BUCKETS][NN_HIDDEN_DIM]
    float W1[NN_INPUT_BUCKETS * NN_HIDDEN_DIM];
    float b1[NN_HIDDEN_DIM];
    // Weights: W2 is [NN_HIDDEN_DIM][NN_MAX_INTENTS]
    float W2[NN_HIDDEN_DIM * NN_MAX_INTENTS];
    float b2[NN_MAX_INTENTS];
} nn_model_t;

typedef struct {
    int intent_id;
    const char *intent_name;
    float confidence;
    bool is_confident;
    int recognized_tokens;
} nn_prediction_t;

// Tokenizer and feature hashing
uint32_t nn_fnv1a_hash(const char *str, size_t len);
int nn_tokenize_and_hash(const char *text, uint8_t *buckets, size_t num_buckets);

// Forward pass and evaluation
void nn_forward(const nn_model_t *model, const uint8_t *features, float *hidden_out, float *probs_out);
nn_prediction_t nn_predict(const nn_model_t *model, const char *text, float confidence_threshold);

#endif /* NN_H */
