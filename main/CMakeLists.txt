# See the build system documentation in IDF programming guide
# for more information about component CMakeLists.txt files.

idf_component_register(
SRCS main.c panel.c draw.c tflite_bridge.cpp model_data_v2.cc # list the source files of this component
INCLUDE_DIRS .                 # optional, add here public include directories
PRIV_INCLUDE_DIRS             # optional, add here private include directories
REQUIRES espressif__esp-tflite-micro esp_lcd esp_timer                 # optional, list the public requirements (component names)
PRIV_REQUIRES cxx                # optional, list the private requirements
)