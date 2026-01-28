import sys
import os

# CONFIGURAÇÃO
INPUT_FILE = "best_model_f8_final_rank2_new.tflite"  # Nome do seu arquivo
OUTPUT_FILE = "model_data.cc" # Nome do arquivo de saída

def convert_to_c_array(input_path, output_path):
    with open(input_path, 'rb') as f:
        data = f.read()

    hex_data = ', '.join([f'0x{byte:02x}' for byte in data])
    
    # Formatação para C++ (ESP32)
    # Note o aligned(16) -> Importante para performance na S3
    c_code = f"""
extern const unsigned char g_model[] __attribute__((aligned(16))) = {{
  {hex_data}
}};

extern const int g_model_len = {len(data)};
"""

    with open(output_path, 'w') as f:
        f.write(c_code)
    
    print(f"Sucesso! Arquivo salvo em: {output_path}")

if __name__ == '__main__':
    convert_to_c_array(INPUT_FILE, OUTPUT_FILE)