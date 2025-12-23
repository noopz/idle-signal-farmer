# BLE Pokemon Collector - Build Commands
# Uses Docker for reproducible ESP-IDF builds

.PHONY: build flash monitor clean menuconfig shell setup build-clang build-clang-oz build-gcc install-clang patch-esp-idf

# Build the project
build:
	docker compose run --rm build

# Flash to connected device
flash:
	docker compose run --rm flash

# Monitor serial output
monitor:
	docker compose run --rm monitor

# Build and flash
all: build flash

# Clean build artifacts
clean:
	docker compose run --rm idf idf.py fullclean

# Open menuconfig
menuconfig:
	docker compose run --rm menuconfig

# Open interactive shell
shell:
	docker compose run --rm shell

# Initial setup - set target to ESP32-S3
setup:
	docker compose run --rm idf idf.py set-target esp32s3

# Build Docker image
docker-build:
	docker compose build

# Flash and monitor
flash-monitor:
	docker compose run --rm idf idf.py -p /dev/ttyUSB0 flash monitor

# Install esp-clang toolchain (experimental)
install-clang:
	docker compose run --rm idf idf_tools.py install esp-clang

# Apply ESP-IDF patches for clang compatibility
patch-esp-idf:
	docker compose run --rm idf bash -c "cd /opt/esp/idf && patch -p1 --forward < /project/patches/esp-idf-clang-fixes.patch || true"

# Build with clang compiler (experimental) - outputs to build-clang/
# Installs clang, patches ESP-IDF for clang compatibility, then builds
build-clang:
	docker compose run --rm idf bash -c "\
		idf_tools.py install esp-clang && \
		eval \"\$$(idf_tools.py export)\" && \
		sed -i 's/switch (event) {/esp_err_t err; switch (event) {/g; s/esp_err_t err;$$/\/\/ err declared above/g' \
			/opt/esp/idf/components/wifi_provisioning/src/scheme_ble.c && \
		export IDF_TOOLCHAIN=clang && \
		idf.py -B build-clang build"

# Build with clang using aggressive size optimization (-Oz)
build-clang-oz:
	docker compose run --rm -e CLANG_OZ=1 idf bash -c "\
		idf_tools.py install esp-clang && \
		eval \"\$$(idf_tools.py export)\" && \
		sed -i 's/switch (event) {/esp_err_t err; switch (event) {/g; s/esp_err_t err;$$/\/\/ err declared above/g' \
			/opt/esp/idf/components/wifi_provisioning/src/scheme_ble.c && \
		export IDF_TOOLCHAIN=clang && \
		idf.py -B build-clang-oz build"

# Build with GCC to build-gcc/ for comparison
build-gcc:
	docker compose run --rm idf idf.py -B build-gcc build
