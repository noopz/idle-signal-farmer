# BLE Pokemon Collector - Build Commands
# Uses Docker for reproducible ESP-IDF builds

.PHONY: build flash monitor clean menuconfig shell setup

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
