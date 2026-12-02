CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
TARGET   = kamus
HEADERS  = src/RedBlackTree.hpp src/Kamus.hpp src/Gimmick.hpp src/Media.hpp \
           src/vendor/stb_image.h src/vendor/pl_mpeg.h

# ---- Dear ImGui (diunduh otomatis ke third_party/imgui jika belum ada) ----
IMGUI     = third_party/imgui
IMGUI_TAG = v1.91.9
IMGUI_URL = https://github.com/ocornut/imgui.git
IMGUI_SRC = $(IMGUI)/imgui.cpp $(IMGUI)/imgui_draw.cpp $(IMGUI)/imgui_tables.cpp \
            $(IMGUI)/imgui_widgets.cpp \
            $(IMGUI)/backends/imgui_impl_glfw.cpp $(IMGUI)/backends/imgui_impl_opengl3.cpp
INCLUDES  = -I$(IMGUI) -I$(IMGUI)/backends

OBJ_DIR = build
OBJS    = $(OBJ_DIR)/src/main.o $(patsubst %.cpp,$(OBJ_DIR)/%.o,$(IMGUI_SRC))

ifeq ($(OS),Windows_NT)
LDLIBS     = -lglfw3 -lopengl32 -lgdi32 -limm32 -lshell32 -lwinmm
CLI_LDLIBS = -lshell32
else
LDLIBS     = -lglfw -lGL -ldl
CLI_LDLIBS =
endif

# Unduh ImGui sekali saja (butuh git). Dilewati untuk `make clean`.
ifneq ($(MAKECMDGOALS),clean)
ifneq ($(MAKECMDGOALS),cli)
ifeq ($(wildcard $(IMGUI)/imgui.cpp),)
$(info Mengunduh Dear ImGui $(IMGUI_TAG) ...)
$(shell git clone --depth 1 --branch $(IMGUI_TAG) $(IMGUI_URL) $(IMGUI))
ifeq ($(wildcard $(IMGUI)/imgui.cpp),)
$(error Gagal mengunduh ImGui. Pasang git (pacman -S git) dan pastikan internet aktif, atau salin ImGui manual ke $(IMGUI))
endif
endif
endif
endif

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) -o $@ $(OBJS) $(LDLIBS)

$(OBJ_DIR)/src/main.o: src/main.cpp $(HEADERS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# ImGui dikompilasi tanpa -Wall agar bersih dari peringatan pihak ketiga
$(OBJ_DIR)/$(IMGUI)/%.o: $(IMGUI)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) -std=c++17 -O2 $(INCLUDES) -c $< -o $@

run: all
	./$(TARGET)

# Versi terminal lama (tanpa GUI, tanpa ImGui/GLFW)
cli: src/main_cli.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -o kamus_cli src/main_cli.cpp $(CLI_LDLIBS)
	./kamus_cli

clean:
	rm -rf $(OBJ_DIR) $(TARGET) $(TARGET).exe kamus_cli kamus_cli.exe

.PHONY: all run cli clean
