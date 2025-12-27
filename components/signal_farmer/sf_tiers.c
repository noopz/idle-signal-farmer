#include "sf_tiers.h"
#include "sf_state.h"
#include "sf_balance.h"
#include "esp_log.h"
#include <math.h>
#include <inttypes.h>

static const char *TAG = "sf_tiers";

// ============================================================================
// TIER 1: THE SQUAT - Upgrade Definitions
// ============================================================================
// 3 categories with real mechanical effects:
// - ANTENNA: RSSI threshold (detect weaker signals)
// - PROCESSOR: Signal capacity (process more signals/sec)
// - STORAGE: Dedup window reduction (reprocess devices faster)
// ============================================================================

static const sf_upgrade_def_t tier1_upgrades[] = {
    // =========================================================================
    // ANTENNA (Category 0) - Each level = +1dB detection range
    // =========================================================================
    {
        .name = "Coat Hanger Dipole",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 0,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = SF_ANTENNA_BASE_COST,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,  // 5% per level
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Pringles Cantenna",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 0,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = SF_ANTENNA_BASE_COST * 4,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Rabbit Ears V2",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 0,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = SF_ANTENNA_BASE_COST * 16,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // PROCESSOR (Category 1) - Each level = +5% cycle bonus
    // =========================================================================
    {
        .name = "Burner Phone SoC",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 0,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = SF_PROCESSOR_BASE_COST,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Raspberry Zero",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 0,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = SF_PROCESSOR_BASE_COST * 4,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Jailbroken Tablet",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 0,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = SF_PROCESSOR_BASE_COST * 16,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // STORAGE (Category 2) - Each level = -10s dedup window
    // =========================================================================
    {
        .name = "Pattern Scanner",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 0,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = SF_STORAGE_BASE_COST_GHOSTS,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Signal Decoder",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 0,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = SF_STORAGE_BASE_COST_GHOSTS * 3,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Ghost Finder",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 0,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 0,
        .base_cost_ghosts = SF_STORAGE_BASE_COST_GHOSTS * 9,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 1,
        .prereq_level = 2
    }
};

// ============================================================================
// TIER 2: THE NODE - Upgrade Definitions
// ============================================================================
// Continues the 3-category structure with higher-tier equipment
// ============================================================================

static const sf_upgrade_def_t tier2_upgrades[] = {
    // =========================================================================
    // ANTENNA (Category 0) - Each level = +1dB detection range
    // =========================================================================
    {
        .name = "Yagi Array",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 1,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 500,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Helical Coil",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 1,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 2000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Waveguide Array",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 1,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 8000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // PROCESSOR (Category 1) - Each level = +5% cycle bonus
    // =========================================================================
    {
        .name = "Pi Cluster",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 1,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 800,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Mining Rig",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 1,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 3200,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "SDR Cluster",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 1,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 12800,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // STORAGE (Category 2) - Each level = -10s dedup window
    // =========================================================================
    {
        .name = "Protocol Analyzer",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 1,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 15,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Beacon Decoder",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 1,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 45,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Exploit Hunter",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 1,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 135,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 1,
        .prereq_level = 2
    }
};

// ============================================================================
// TIER 3: THE SUBNET - Upgrade Definitions
// ============================================================================
// Warehouse-scale equipment, industrial theme
// ============================================================================

static const sf_upgrade_def_t tier3_upgrades[] = {
    // =========================================================================
    // ANTENNA (Category 0) - Each level = +1dB detection range
    // =========================================================================
    {
        .name = "Patch Array",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 2,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 4000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Beam Former",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 2,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 16000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Phased Array",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 2,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 64000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // PROCESSOR (Category 1) - Each level = +5% cycle bonus
    // =========================================================================
    {
        .name = "FPGA Board",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 2,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 6400,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "GPU Cluster",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 2,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 25600,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "ASIC Miner",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 2,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 102400,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // STORAGE (Category 2) - Each level = -10s dedup window
    // =========================================================================
    {
        .name = "Packet Sniffer",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 2,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 120,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Spectrum Analyzer",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 2,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 360,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Deep Inspector",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 2,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 1080,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 1,
        .prereq_level = 2
    }
};

// ============================================================================
// TIER 4: THE MESH - Upgrade Definitions
// ============================================================================
// Industrial loft, coordinated network equipment
// ============================================================================

static const sf_upgrade_def_t tier4_upgrades[] = {
    // =========================================================================
    // ANTENNA (Category 0) - Each level = +1dB detection range
    // =========================================================================
    {
        .name = "Mesh Network",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 3,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 32000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Smart Reflectors",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 3,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 128000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Active Repeaters",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 3,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 512000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // PROCESSOR (Category 1) - Each level = +5% cycle bonus
    // =========================================================================
    {
        .name = "Server Rack",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 3,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 51200,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Blade Servers",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 3,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 204800,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "HPC Cluster",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 3,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 819200,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // STORAGE (Category 2) - Each level = -10s dedup window
    // =========================================================================
    {
        .name = "ML Classifier",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 3,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 960,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Neural Network",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 3,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 2880,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Pattern Engine",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 3,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 8640,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 1,
        .prereq_level = 2
    }
};

// ============================================================================
// TIER 5: THE GRID - Upgrade Definitions
// ============================================================================
// Underground facility, serious infrastructure
// ============================================================================

static const sf_upgrade_def_t tier5_upgrades[] = {
    // =========================================================================
    // ANTENNA (Category 0) - Each level = +1dB detection range
    // =========================================================================
    {
        .name = "Distributed Array",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 4,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 256000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Adaptive Filter",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 4,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 1024000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Quantum Receiver",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 4,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 4096000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // PROCESSOR (Category 1) - Each level = +5% cycle bonus
    // =========================================================================
    {
        .name = "Supercomputer",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 4,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 409600,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Vector Engine",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 4,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 1638400,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Tensor Core",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 4,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 6553600,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // STORAGE (Category 2) - Each level = -10s dedup window
    // =========================================================================
    {
        .name = "AI Decoder",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 4,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 7680,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Deep Learning",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 4,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 23040,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Anomaly Detector",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 4,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 25920,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 1,
        .prereq_level = 2
    }
};

// ============================================================================
// TIER 6: THE NEXUS - Upgrade Definitions
// ============================================================================
// Repurposed telecom building, professional-grade equipment
// ============================================================================

static const sf_upgrade_def_t tier6_upgrades[] = {
    // =========================================================================
    // ANTENNA (Category 0) - Each level = +1dB detection range
    // =========================================================================
    {
        .name = "Telecom Array",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 5,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 2048000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Cell Tower Mod",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 5,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 8192000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Microwave Link",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 5,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 32768000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // PROCESSOR (Category 1) - Each level = +5% cycle bonus
    // =========================================================================
    {
        .name = "Carrier-Grade CPU",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 5,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 3276800,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "5G Baseband",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 5,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 13107200,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "DPU Array",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 5,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 52428800,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // STORAGE (Category 2) - Each level = -10s dedup window
    // =========================================================================
    {
        .name = "Protocol Fuzzer",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 5,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 7680,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Reverse Engineer",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 5,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 23040,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Zero-Day Hunter",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 5,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 65535,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 1,
        .prereq_level = 2
    }
};

// ============================================================================
// TIER 7: THE LATTICE - Upgrade Definitions
// ============================================================================
// Satellite uplink station, military-grade equipment
// ============================================================================

static const sf_upgrade_def_t tier7_upgrades[] = {
    // =========================================================================
    // ANTENNA (Category 0) - Each level = +1dB detection range
    // =========================================================================
    {
        .name = "Satellite Dish",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 6,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 16384000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Ground Station",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 6,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 65536000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Orbital Relay",
        .description = "+1dB range/lv",
        .category = UPGRADE_CAT_ANTENNA,
        .tier = 6,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 262144000,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // PROCESSOR (Category 1) - Each level = +5% cycle bonus
    // =========================================================================
    {
        .name = "Satellite Modem",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 6,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 26214400,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Signal Processor",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 6,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 104857600,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Photonic Core",
        .description = "+5% cycles/lv",
        .category = UPGRADE_CAT_PROCESSOR,
        .tier = 6,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 419430400,
        .base_cost_ghosts = 0,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.05f,
        .prereq_slot = 1,
        .prereq_level = 2
    },

    // =========================================================================
    // STORAGE (Category 2) - Each level = -10s dedup window
    // =========================================================================
    {
        .name = "SIGINT Suite",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 6,
        .slot = 0,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 10000,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0xFF,
        .prereq_level = 0
    },
    {
        .name = "Cryptanalysis",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 6,
        .slot = 1,
        .max_level = 3,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 30000,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 0,
        .prereq_level = 2
    },
    {
        .name = "Black Box Probe",
        .description = "+10% rare find",
        .category = UPGRADE_CAT_STORAGE,
        .tier = 6,
        .slot = 2,
        .max_level = 2,
        .base_cost_cycles = 0,
        .base_cost_ghosts = 65535,
        .cost_multiplier = SF_COST_MULTIPLIER,
        .effect_per_level = 0.10f,
        .prereq_slot = 1,
        .prereq_level = 2
    }
};

// ============================================================================
// TIER 8: THE OMNINET - Upgrade Definitions
// ============================================================================
// Global network, quantum-level dominance (no upgrades - final tier)
// ============================================================================

static const sf_upgrade_def_t tier8_upgrades[] = {};

// ============================================================================
// TIER DEFINITIONS
// ============================================================================

static const sf_tier_def_t tier_defs[] = {
    // TIER 1: THE SQUAT
    {
        .name = "The Squat",
        .description = "Abandoned apartment, stolen power, bare wires",
        .tier_id = 0,
        .unlock_cost_cycles = 0,
        .unlock_cost_ghosts = 0,
        .unlock_cost_cred = 0,
        .prereq_tier = 0xFF,        // No prerequisite (starting tier)
        .upgrade_count = sizeof(tier1_upgrades) / sizeof(sf_upgrade_def_t),
        .upgrades = tier1_upgrades
    },

    // TIER 2: THE NODE
    {
        .name = "The Node",
        .description = "Server closet, multiple antennas",
        .tier_id = 1,
        .unlock_cost_cycles = 10000,
        .unlock_cost_ghosts = 0,
        .unlock_cost_cred = 0,
        .prereq_tier = 0xFF,        // No tier prerequisite, just cost
        .upgrade_count = sizeof(tier2_upgrades) / sizeof(sf_upgrade_def_t),
        .upgrades = tier2_upgrades
    },

    // TIER 3: THE SUBNET
    {
        .name = "The Subnet",
        .description = "Warehouse, array of receivers",
        .tier_id = 2,
        .unlock_cost_cycles = 75000,
        .unlock_cost_ghosts = 0,
        .unlock_cost_cred = 0,
        .prereq_tier = 0xFF,
        .upgrade_count = sizeof(tier3_upgrades) / sizeof(sf_upgrade_def_t),
        .upgrades = tier3_upgrades
    },

    // TIER 4: THE MESH
    {
        .name = "The Mesh",
        .description = "Industrial loft, coordinated network",
        .tier_id = 3,
        .unlock_cost_cycles = 600000,
        .unlock_cost_ghosts = 0,
        .unlock_cost_cred = 0,
        .prereq_tier = 0xFF,
        .upgrade_count = sizeof(tier4_upgrades) / sizeof(sf_upgrade_def_t),
        .upgrades = tier4_upgrades
    },

    // TIER 5: THE GRID
    {
        .name = "The Grid",
        .description = "Underground facility, serious infrastructure",
        .tier_id = 4,
        .unlock_cost_cycles = 4000000,
        .unlock_cost_ghosts = 50,
        .unlock_cost_cred = 0,
        .prereq_tier = 0xFF,
        .upgrade_count = sizeof(tier5_upgrades) / sizeof(sf_upgrade_def_t),
        .upgrades = tier5_upgrades
    },

    // TIER 6: THE NEXUS
    {
        .name = "The Nexus",
        .description = "Repurposed telecom building",
        .tier_id = 5,
        .unlock_cost_cycles = 15000000,
        .unlock_cost_ghosts = 200,
        .unlock_cost_cred = 0,
        .prereq_tier = 0xFF,
        .upgrade_count = sizeof(tier6_upgrades) / sizeof(sf_upgrade_def_t),
        .upgrades = tier6_upgrades
    },

    // TIER 7: THE LATTICE
    {
        .name = "The Lattice",
        .description = "Satellite uplink station",
        .tier_id = 6,
        .unlock_cost_cycles = 50000000,
        .unlock_cost_ghosts = 500,
        .unlock_cost_cred = 0,
        .prereq_tier = 0xFF,
        .upgrade_count = sizeof(tier7_upgrades) / sizeof(sf_upgrade_def_t),
        .upgrades = tier7_upgrades
    },

    // TIER 8: THE OMNINET
    {
        .name = "The Omninet",
        .description = "Global network, total dominance",
        .tier_id = 7,
        .unlock_cost_cycles = 150000000,
        .unlock_cost_ghosts = 1000,
        .unlock_cost_cred = 0,
        .prereq_tier = 0xFF,
        .upgrade_count = sizeof(tier8_upgrades) / sizeof(sf_upgrade_def_t),
        .upgrades = tier8_upgrades
    }
};

#define TIER_COUNT (sizeof(tier_defs) / sizeof(sf_tier_def_t))

// ============================================================================
// PUBLIC API IMPLEMENTATION
// ============================================================================

// Get the currently active tier
uint8_t sf_tier_get_current(void) {
    const sf_game_state_t *state = sf_state_get();
    if (state == NULL) {
        ESP_LOGW(TAG, "Game state not initialized");
        return 0;
    }
    return state->current_tier;
}

// Get tier definition
const sf_tier_def_t* sf_tier_get_def(uint8_t tier_id) {
    if (tier_id >= TIER_COUNT) {
        ESP_LOGW(TAG, "Invalid tier ID: %d", tier_id);
        return NULL;
    }
    return &tier_defs[tier_id];
}

// Check if player can unlock a tier
bool sf_tier_can_unlock(uint8_t tier_id) {
    if (tier_id >= TIER_COUNT) {
        return false;
    }

    const sf_game_state_t *state = sf_state_get();
    if (state == NULL) {
        return false;
    }

    // Already unlocked?
    if (state->tier_unlocked[tier_id]) {
        ESP_LOGD(TAG, "Tier %d already unlocked", tier_id);
        return false;
    }

    const sf_tier_def_t *tier = &tier_defs[tier_id];

    // Check prerequisite tier
    if (tier->prereq_tier != 0xFF && !state->tier_unlocked[tier->prereq_tier]) {
        ESP_LOGD(TAG, "Tier %d requires tier %d", tier_id, tier->prereq_tier);
        return false;
    }

    // Check resources
    const sf_resources_t *resources = sf_state_get_resources();
    if (resources == NULL) {
        return false;
    }

    if (resources->cycles < tier->unlock_cost_cycles) {
        ESP_LOGD(TAG, "Insufficient cycles: have %llu, need %llu",
                 resources->cycles, tier->unlock_cost_cycles);
        return false;
    }

    if (resources->ghosts < tier->unlock_cost_ghosts) {
        ESP_LOGD(TAG, "Insufficient ghosts: have %" PRIu32 ", need %u",
                 resources->ghosts, tier->unlock_cost_ghosts);
        return false;
    }

    if (resources->cred < tier->unlock_cost_cred) {
        ESP_LOGD(TAG, "Insufficient cred: have %u, need %u",
                 resources->cred, tier->unlock_cost_cred);
        return false;
    }

    return true;
}

// Unlock a tier
esp_err_t sf_tier_unlock(uint8_t tier_id) {
    if (tier_id >= TIER_COUNT) {
        ESP_LOGE(TAG, "Invalid tier ID: %d", tier_id);
        return ESP_ERR_INVALID_ARG;
    }

    if (!sf_tier_can_unlock(tier_id)) {
        ESP_LOGW(TAG, "Cannot unlock tier %d", tier_id);
        return ESP_ERR_INVALID_STATE;
    }

    const sf_tier_def_t *tier = &tier_defs[tier_id];

    // Spend resources
    sf_resources_t cost = {
        .cycles = tier->unlock_cost_cycles,
        .ghosts = tier->unlock_cost_ghosts,
        .exploits = 0,
        .cred = tier->unlock_cost_cred
    };

    if (!sf_state_spend_resources(&cost)) {
        ESP_LOGE(TAG, "Failed to spend resources for tier %d", tier_id);
        return ESP_ERR_INVALID_STATE;
    }

    // Mark tier as unlocked in game state
    esp_err_t err = sf_state_unlock_tier(tier_id);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to mark tier %d as unlocked", tier_id);
        return err;
    }

    ESP_LOGI(TAG, "Unlocked tier %d: %s", tier_id, tier->name);

    // Save state after unlock
    sf_state_save();

    return ESP_OK;
}

// ============================================================================
// HELPER FUNCTIONS
// ============================================================================

// Get upgrade definition by indices
const sf_upgrade_def_t* sf_tier_get_upgrade(uint8_t tier_id,
                                             sf_upgrade_category_t category,
                                             uint8_t slot) {
    const sf_tier_def_t *tier = sf_tier_get_def(tier_id);
    if (tier == NULL) {
        return NULL;
    }

    // Linear search through upgrades for matching category and slot
    for (uint8_t i = 0; i < tier->upgrade_count; i++) {
        const sf_upgrade_def_t *upgrade = &tier->upgrades[i];
        if (upgrade->category == category && upgrade->slot == slot) {
            return upgrade;
        }
    }

    return NULL;
}

// Get total count of tiers
uint8_t sf_tier_get_count(void) {
    return TIER_COUNT;
}
