CC      = gcc
CFLAGS  += -Wall -Werror -std=gnu99 -g
LDFLAGS += -lpthread

# SDL2
CFLAGS  += $(shell sdl2-config --cflags)
LDFLAGS += $(shell sdl2-config --libs) -lSDL2_image -lm
CFLAGS += -Ishared

# Каталоги
APP_DIR     = app
MODUL_DIR   = modul
SHARED_DIR  = shared
BIN_DIR     = bin

# Выходные бинарники
BINARIES = $(BIN_DIR)/application $(BIN_DIR)/worker

# Общие исходники
COMMON_SRCS = \
	$(SHARED_DIR)/complexnum.c \
	$(APP_DIR)/event_queue.c \
	$(SHARED_DIR)/messages.c \
	$(APP_DIR)/utils.c \
	$(SHARED_DIR)/prg_io_nonblock.c

COMMON_OBJS = $(COMMON_SRCS:.c=.o)

# Исходники приложения
APPLICATION_SRCS = \
	$(APP_DIR)/gui.c \
	$(APP_DIR)/computation.c \
	$(APP_DIR)/keyboard.c \
	$(APP_DIR)/xwin_sdl.c \
	$(APP_DIR)/main.c \
	$(APP_DIR)/prgsem.c

APPLICATION_OBJS = $(APPLICATION_SRCS:.c=.o)

# Исходники worker-а
WORKER_SRCS = $(MODUL_DIR)/modul.c
WORKER_OBJS = $(WORKER_SRCS:.c=.o)

# Цель по умолчанию
all: $(BIN_DIR) $(BINARIES)

# Бинарники
$(BIN_DIR)/application: $(COMMON_OBJS) $(APPLICATION_OBJS)
	$(CC) $^ $(LDFLAGS) -o $@

$(BIN_DIR)/worker: $(COMMON_OBJS) $(WORKER_OBJS)
	$(CC) $^ $(LDFLAGS) -o $@

# Каталог bin если не существует
$(BIN_DIR):
	mkdir -p $@

# Правила сборки object файлов
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Очистка
clean:
	rm -f $(APP_DIR)/*.o $(MODUL_DIR)/*.o $(SHARED_DIR)/*.o $(BINARIES)