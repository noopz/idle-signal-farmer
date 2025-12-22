# BLE Pokemon Collector - ESP-IDF Build Environment
# Using official Espressif IDF Docker image

FROM espressif/idf:v5.2.2

# Install additional tools
RUN apt-get update && apt-get install -y \
    python3-pip \
    && rm -rf /var/lib/apt/lists/*

# Set working directory
WORKDIR /project

# Default command - build the project
CMD ["idf.py", "build"]
