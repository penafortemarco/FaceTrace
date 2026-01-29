#include "tflite_bridge.h"
#include "esp_heap_caps.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_log.h"
#include "tensorflow/lite/micro/system_setup.h"
#include "tensorflow/lite/schema/schema_generated.h" 
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"

// Declaração do modelo
extern const unsigned char g_model[];
extern const int g_model_len;

// CONFIGURAÇÃO DE MEMÓRIA
// 60KB para Arena (ajuste se necessário)
const int kTensorArenaSize = 2000 * 1024;
uint8_t* tensor_arena = nullptr;

namespace {
    const tflite::Model* model = nullptr;
    tflite::MicroInterpreter* interpreter = nullptr;
    TfLiteTensor* input_tensor = nullptr;
    TfLiteTensor* output_tensor = nullptr;
    
    // Define quantas operações diferentes sua rede usa.
    // 15 é um número seguro para uma CNN padrão.
    static tflite::MicroMutableOpResolver<45>* resolver = nullptr;
}

bool CNN_init(void) {
    tflite::InitializeTarget();

    if (tensor_arena == nullptr) {
        tensor_arena = (uint8_t*) heap_caps_aligned_alloc(16, kTensorArenaSize, MALLOC_CAP_SPIRAM);
    }
    if (tensor_arena == nullptr) {
        MicroPrintf("ERRO CRITICO: Falha ao alocar Arena na PSRAM via heap_caps_aligned_alloc.");
        MicroPrintf("Verifique se 'Component config -> ESP32S3-specific -> Support for external RAM' esta ativado no menuconfig.");
        return false;
    }
    
    model = tflite::GetModel(g_model);
    if (model->version() != TFLITE_SCHEMA_VERSION) {
        MicroPrintf("Erro: Schema mismatch! Esperado %d, Recebido %d", TFLITE_SCHEMA_VERSION, model->version());
        return false;
    }

	static tflite::MicroMutableOpResolver<45> micro_resolver;
    
    // Camadas CNN
    micro_resolver.AddConv2D();
    micro_resolver.AddDepthwiseConv2D();
    micro_resolver.AddFullyConnected(); 
    micro_resolver.AddSoftmax();       
    micro_resolver.AddReshape();
    
    // Estrutura e Pooling
    micro_resolver.AddPad();           
    micro_resolver.AddMean();          
    micro_resolver.AddAdd();           
    micro_resolver.AddAveragePool2D();
    
    micro_resolver.AddRelu();
    micro_resolver.AddRelu6();        
    micro_resolver.AddHardSwish();  
    micro_resolver.AddLogistic();
    
    // Matemática
    micro_resolver.AddMul();           
    micro_resolver.AddSub();
  
    // Quantização
    micro_resolver.AddQuantize();
    micro_resolver.AddDequantize();
    
    resolver = &micro_resolver;

    // Cria o Interpretador
    static tflite::MicroInterpreter static_interpreter(
        model, *resolver, tensor_arena, kTensorArenaSize);
    interpreter = &static_interpreter;

    if (interpreter->AllocateTensors() != kTfLiteOk) {
        MicroPrintf("ERRO CRITICO: Falha ao alocar tensores. Aumente kTensorArenaSize!");
        return false;
    }

    input_tensor = interpreter->input(0);
    output_tensor = interpreter->output(0);
    
    MicroPrintf("TFLite Init OK. Input size: %d bytes", input_tensor->bytes);
    return true;
}

bool CNN_invoke(void) {
    if (interpreter == nullptr) return false;
    
    TfLiteStatus invoke_status = interpreter->Invoke();
    
    if (invoke_status != kTfLiteOk) {
        MicroPrintf("Erro na inferencia.");
        return false;
    }
    return true;
}

uint8_t* get_input_buffer(void) {
    if (input_tensor == nullptr) return nullptr;
    return input_tensor->data.uint8;
}

int get_best_class_index(void) {
    if (output_tensor == nullptr) return -1;
    
    int max_index = 0;
    int num_classes = output_tensor->dims->data[1];

    uint8_t max_val = output_tensor->data.uint8[0];
    for (int i = 1; i < num_classes; i++) {
        if (output_tensor->data.uint8[i] > max_val) {
            max_val = output_tensor->data.uint8[i];
            max_index = i;
        }
    }
    
    return max_index;
}

float get_class_score(int index) {
    if (output_tensor == nullptr) return 0.0f;
    if (output_tensor->type == kTfLiteUInt8) return (float)output_tensor->data.uint8[index];
    
    return 0.0f;
}

void CNN_print_debug_scores(void) {
    if (output_tensor == nullptr) return;

    int num_classes = output_tensor->dims->data[1];
    MicroPrintf("------ CNN PREDICTIONS ------");
    
    float scale = output_tensor->params.scale;
    int32_t zero_point = output_tensor->params.zero_point;
    if (scale == 0) scale = 1.0f; // Proteção

    char id_name[16];
    for (int i = 0; i < num_classes; i++) {
        uint8_t raw = output_tensor->data.uint8[i];
        float prob = (raw - zero_point) * scale;
        // Here, the CLASS_ID 1 is CLASS 0 ("Felipe" is te)
        switch (i) {
            case 0: strcpy(id_name, "Felipe"); break;
            case 1: strcpy(id_name, "Marco");  break;
            case 2: strcpy(id_name, "Caio");   break;
            case 3: strcpy(id_name, "Davi");   break;
            case 4: strcpy(id_name, "Leo");    break;
            case 5: strcpy(id_name, "Unrecognized");    break;
            default: strcpy(id_name, "ERROR?!?");
        }
        MicroPrintf("[%s] UINT8: %d | Prob: %.1f %%", id_name, raw, (double)(prob * 100.0));
    }
    
    MicroPrintf("-----------------------------");
}