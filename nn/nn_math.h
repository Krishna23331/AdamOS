#ifndef NN_MATH_H
#define NN_MATH_H

/*
 * nn_math.h - libm-free mathematical functions for Adam-AI.
 * Completely freestanding; runs identically on host and bare-metal kernel.
 */

static inline float nn_fast_exp(float x) {
    // 8-term Taylor series expansion for e^x with bounds clamping
    if (x < -12.0f) return 0.0f;
    if (x > 12.0f)  x = 12.0f;

    float sum = 1.0f;
    float term = 1.0f;
    for (int i = 1; i <= 8; i++) {
        term *= x / (float)i;
        sum += term;
    }
    return sum;
}

static inline float nn_fast_tanh(float x) {
    if (x > 4.5f) return 1.0f;
    if (x < -4.5f) return -1.0f;
    float e2x = nn_fast_exp(2.0f * x);
    return (e2x - 1.0f) / (e2x + 1.0f);
}

static inline float nn_fast_gelu(float x) {
    // GELU(x) = 0.5 * x * (1 + tanh(sqrt(2/pi) * (x + 0.044715 * x^3)))
    float x3 = x * x * x;
    float inner = 0.7978845608f * (x + 0.044715f * x3);
    return 0.5f * x * (1.0f + nn_fast_tanh(inner));
}

#endif /* NN_MATH_H */
