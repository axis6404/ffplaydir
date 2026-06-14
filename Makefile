# Compiler and flags
CC     ?= gcc
CFLAGS += -O2 -Wall
LIBS   = -lX11

# Directory paths
PREFIX    ?= $(HOME)/.local
BIN_DIR   = $(PREFIX)/bin
KDE6_DIR  = $(PREFIX)/share/kio/servicemenus
PCMAN_DIR = $(PREFIX)/share/file-manager/actions

TARGET        = ffplaydir
KDE_SRC       = ffplaydir-kde6.desktop
PCMAN_SRC     = ffplaydir-pcmanfm-qt.desktop
FINAL_DESKTOP = ffplaydir.desktop

.PHONY: all compile install clean uninstall

# Default action
all: compile

compile: $(TARGET)

$(TARGET): ffplaydir.c
	@echo "Compiling C controller with X11 support..."
	$(CC) $(CFLAGS) ffplaydir.c -o $(TARGET) $(LIBS)
	@echo "Stripping debug symbols from $(TARGET)..."
	strip $(TARGET)
	@echo "Compilation successful: $(TARGET)"

install: compile
	@echo "Creating destination directories..."
	mkdir -p $(BIN_DIR)
	mkdir -p $(KDE6_DIR)
	mkdir -p $(PCMAN_DIR)

	@echo "Installing binary to $(BIN_DIR)..."
	cp $(TARGET) $(BIN_DIR)/
	chmod 755 $(BIN_DIR)/$(TARGET)

	@echo "Installing KDE6 Service Menu..."
	cp $(KDE_SRC) $(KDE6_DIR)/$(FINAL_DESKTOP)
	chmod 644 $(KDE6_DIR)/$(FINAL_DESKTOP)

	@echo "Installing PCManFM-Qt Custom Action..."
	cp $(PCMAN_SRC) $(PCMAN_DIR)/$(FINAL_DESKTOP)
	chmod 644 $(PCMAN_DIR)/$(FINAL_DESKTOP)

	@echo "--------------------------------------------------"
	@echo "Installation successful!"
	@echo "--------------------------------------------------"
	@echo "Please restart your file manager to apply changes."

uninstall:
	@echo "Removing installed files..."
	rm -f $(BIN_DIR)/$(TARGET)
	rm -f $(KDE6_DIR)/$(FINAL_DESKTOP)
	rm -f $(PCMAN_DIR)/$(FINAL_DESKTOP)
	@echo "Uninstallation complete."

clean:
	rm -f $(TARGET)
	@echo "Cleanup complete."
