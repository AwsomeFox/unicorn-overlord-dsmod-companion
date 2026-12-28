TITLE_ID       := 010069401ADB8000
BUILD_ID       := C841FFE2717FF03A13990480C51DA73F091C04FA000000000000000000000000
VERSION        ?= 0.1.0-alpha.1
PKG_DIR        := packages/UnicornOverlord
DIST_DIR       := dist
BUILD_DIR      := build
ANDROID_SO     := $(BUILD_DIR)/android-arm64-v8a/$(TITLE_ID).so
MACOS_SO       := $(BUILD_DIR)/macos-arm64/$(TITLE_ID).so

# Auto-detect Android NDK clang on macOS or Linux (override with ANDROID_CC=...)
NDK_HOME       ?= $(shell \
	if [ -n "$$ANDROID_NDK_LATEST_HOME" ]; then echo "$$ANDROID_NDK_LATEST_HOME"; \
	elif [ -n "$$ANDROID_NDK_HOME" ]; then echo "$$ANDROID_NDK_HOME"; \
	elif [ -n "$$ANDROID_NDK_ROOT" ]; then echo "$$ANDROID_NDK_ROOT"; \
	elif [ -d "$$HOME/Library/Android/sdk/ndk" ]; then ls -d "$$HOME/Library/Android/sdk/ndk"/* 2>/dev/null | sort -V | tail -n1; \
	elif [ -d "$$HOME/Android/Sdk/ndk" ]; then ls -d "$$HOME/Android/Sdk/ndk"/* 2>/dev/null | sort -V | tail -n1; \
	fi)
HOST_TAG       := $(shell uname -s | tr '[:upper:]' '[:lower:]')-x86_64
ANDROID_CC     ?= $(NDK_HOME)/toolchains/llvm/prebuilt/$(HOST_TAG)/bin/aarch64-linux-android24-clang
ANDROID_STRIP  ?= $(NDK_HOME)/toolchains/llvm/prebuilt/$(HOST_TAG)/bin/llvm-strip
SHA256_CMD     := $(shell command -v sha256sum >/dev/null 2>&1 && echo "sha256sum" || echo "shasum -a 256")

HOST_CC        ?= cc
CFLAGS_COMMON  := -O2 -std=c11 -Wall -Wextra -Iinclude -Inative -fvisibility=hidden

.PHONY: all manifest android macos test package clean

all: package

manifest:
	python3 tools/gen_manifest.py

android: $(ANDROID_SO)

$(ANDROID_SO): native/companion.c native/uo_data.h native/uo_cpk.h include/third_party/bcdec.h include/core/mods/dsmod_module_abi.h include/core/mods/dsmod_module_extensions.h
	@if [ ! -x "$(ANDROID_CC)" ]; then \
		echo "Error: Android NDK clang not found at '$(ANDROID_CC)'. Set ANDROID_NDK_HOME or ANDROID_CC."; \
		exit 1; \
	fi
	mkdir -p $(dir $@)
	$(ANDROID_CC) $(CFLAGS_COMMON) -fPIC -shared native/companion.c -lm -o $@
	$(ANDROID_STRIP) --strip-unneeded $@

macos: $(MACOS_SO)

$(MACOS_SO): native/companion.c native/uo_data.h native/uo_cpk.h include/third_party/bcdec.h include/core/mods/dsmod_module_abi.h include/core/mods/dsmod_module_extensions.h
	mkdir -p $(dir $@)
	$(HOST_CC) $(CFLAGS_COMMON) -fPIC -shared native/companion.c -lm -o $@

test: $(BUILD_DIR)/test_companion
	$(BUILD_DIR)/test_companion

$(BUILD_DIR)/test_companion: native/test_companion.c native/companion.c native/uo_data.h native/uo_cpk.h include/third_party/bcdec.h include/core/mods/dsmod_module_abi.h include/core/mods/dsmod_module_extensions.h
	mkdir -p $(BUILD_DIR)
	$(HOST_CC) -O2 -std=c11 -Wall -Wextra -Iinclude -Inative native/test_companion.c -lm -o $@

package: manifest android
	mkdir -p $(DIST_DIR)
	python3 tools/build_dualscreen_package.py \
		--package $(PKG_DIR) \
		--output $(DIST_DIR) \
		--title-id $(TITLE_ID) \
		--name "Unicorn Overlord" \
		--version $(VERSION) \
		--module android-arm64-v8a=$(ANDROID_SO) \
		--abi 1 \
		--build-id $(BUILD_ID) \
		--min-runtime 18
	cd $(DIST_DIR) && $(SHA256_CMD) $(TITLE_ID).dsmod.zip > $(TITLE_ID).dsmod.zip.sha256

clean:
	rm -rf $(BUILD_DIR) $(DIST_DIR)
