// main/tflite_bridge.h
#ifndef TFLITE_BRIDGE_H
#define TFLITE_BRIDGE_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Apenas declarações simples! NADA de 'namespace', 'class' ou includes do tensorflow aqui.
bool CNN_init(void);
uint8_t* get_input_buffer(void);
bool CNN_invoke(void);
int get_best_class_index(void);
float get_class_score(int index);
void CNN_print_debug_scores(void);
#ifdef __cplusplus
}
#endif

#endif // TFLITE_BRIDGE_H