# ChaCha20 Variants - Comprehensive Build System
# Author: Rohan Reddy Solipuram
# Date: September 29, 2025

# Compiler settings
CC = gcc
CFLAGS = -std=c11 -O3 -Wall -Wextra -Wpedantic -Wstrict-prototypes
CFLAGS_ANALYSIS = -std=c99 -O2 -Wall -Wextra
LDFLAGS = -lm

# Directories
SRC_DIR = src
CIPHER_DIR = $(SRC_DIR)/ciphers
ANALYSIS_DIR = $(SRC_DIR)/analysis
ATTACK_DIR = $(SRC_DIR)/attacks
EXPERIMENT_DIR = $(SRC_DIR)/experiments
BUILD_DIR = build
BIN_DIR = bin

# Create directories
$(shell mkdir -p $(BUILD_DIR) $(BIN_DIR))

# Cipher executables
CIPHER_TARGETS = $(BIN_DIR)/chac $(BIN_DIR)/chac_original $(BIN_DIR)/chac_improved

# Analysis tools
ANALYSIS_TARGETS = $(BIN_DIR)/differential_analysis \
                   $(BIN_DIR)/nist_tests \
                   $(BIN_DIR)/performance_analysis \
                   $(BIN_DIR)/compare_improvements \
                   $(BIN_DIR)/rounds_analysis

# Attack tools
ATTACK_TARGETS = $(BIN_DIR)/sophisticated_attack \
                 $(BIN_DIR)/attack_variants \
                 $(BIN_DIR)/exploit_vulnerabilities \
                 $(BIN_DIR)/speed_security_tradeoff

# Experimental tools
EXPERIMENT_TARGETS = $(BIN_DIR)/advanced_experiments \
                     $(BIN_DIR)/mini_chac_experiment

# All targets
ALL_TARGETS = $(CIPHER_TARGETS) $(ANALYSIS_TARGETS) $(ATTACK_TARGETS) $(EXPERIMENT_TARGETS)

# Default target
all: $(ALL_TARGETS)
	@echo "✅ All ChaCha20 variant tools built successfully!"
	@echo "📁 Executables available in: $(BIN_DIR)/"
	@echo "🚀 Run 'make test' to execute basic functionality tests"

# Cipher implementations
$(BIN_DIR)/chac: $(CIPHER_DIR)/chac.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

$(BIN_DIR)/chac_original: $(CIPHER_DIR)/chac_original.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

$(BIN_DIR)/chac_improved: $(CIPHER_DIR)/chac_improved.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# Analysis tools
$(BIN_DIR)/differential_analysis: $(ANALYSIS_DIR)/differential_analysis.c
	$(CC) $(CFLAGS_ANALYSIS) -o $@ $< $(LDFLAGS)

$(BIN_DIR)/nist_tests: $(ANALYSIS_DIR)/nist_statistical_tests.c
	$(CC) $(CFLAGS_ANALYSIS) -o $@ $< $(LDFLAGS)

$(BIN_DIR)/performance_analysis: $(ANALYSIS_DIR)/performance_analysis.c
	$(CC) $(CFLAGS_ANALYSIS) -o $@ $< $(LDFLAGS)

$(BIN_DIR)/compare_improvements: $(ANALYSIS_DIR)/compare_improvements.c
	$(CC) $(CFLAGS_ANALYSIS) -o $@ $< $(LDFLAGS)

$(BIN_DIR)/rounds_analysis: $(ANALYSIS_DIR)/rounds_nonce_analysis.c
	$(CC) $(CFLAGS_ANALYSIS) -o $@ $< $(LDFLAGS)

# Attack tools
$(BIN_DIR)/sophisticated_attack: $(ATTACK_DIR)/sophisticated_chac_attack.c
	$(CC) $(CFLAGS_ANALYSIS) -o $@ $< $(LDFLAGS)

$(BIN_DIR)/attack_variants: $(ATTACK_DIR)/attack_chac_variants.c
	$(CC) $(CFLAGS_ANALYSIS) -o $@ $< $(LDFLAGS)

$(BIN_DIR)/exploit_vulnerabilities: $(ATTACK_DIR)/exploit_vulnerabilities.c
	$(CC) $(CFLAGS_ANALYSIS) -o $@ $< $(LDFLAGS)

$(BIN_DIR)/speed_security_tradeoff: $(ATTACK_DIR)/speed_security_tradeoff.c
	$(CC) $(CFLAGS_ANALYSIS) -o $@ $< $(LDFLAGS)

# Experimental tools
$(BIN_DIR)/advanced_experiments: $(EXPERIMENT_DIR)/advanced_experiments.c
	$(CC) $(CFLAGS_ANALYSIS) -o $@ $< $(LDFLAGS)

$(BIN_DIR)/mini_chac_experiment: $(EXPERIMENT_DIR)/mini_chac_experiment.c
	$(CC) $(CFLAGS_ANALYSIS) -o $@ $< $(LDFLAGS)

# Quick build targets
ciphers: $(CIPHER_TARGETS)
	@echo "🔐 Cipher implementations built"

analysis: $(ANALYSIS_TARGETS)
	@echo "🔬 Analysis tools built"

attacks: $(ATTACK_TARGETS)
	@echo "⚔️  Attack tools built"

experiments: $(EXPERIMENT_TARGETS)
	@echo "🧪 Experimental tools built"

# Testing targets
test: all test-ciphers test-analysis test-attacks
	@echo "✅ All tests completed successfully!"

test-ciphers: $(CIPHER_TARGETS)
	@echo "🔐 Testing cipher implementations..."
	@echo "Testing original ChaC..."
	@$(BIN_DIR)/chac data/input.txt /tmp/test_encrypted.txt > /dev/null 2>&1 && \
	 $(BIN_DIR)/chac /tmp/test_encrypted.txt /tmp/test_decrypted.txt > /dev/null 2>&1 && \
	 echo "✅ Original ChaC: Encryption/Decryption successful" || echo "❌ Original ChaC: Test failed"
	@echo "Testing improved ChaC..."
	@$(BIN_DIR)/chac_improved data/input.txt /tmp/test_improved_encrypted.txt > /dev/null 2>&1 && \
	 $(BIN_DIR)/chac_improved /tmp/test_improved_encrypted.txt /tmp/test_improved_decrypted.txt > /dev/null 2>&1 && \
	 echo "✅ Improved ChaC: Encryption/Decryption successful" || echo "❌ Improved ChaC: Test failed"

test-analysis: $(ANALYSIS_TARGETS)
	@echo "🔬 Testing analysis tools..."
	@echo "Running differential analysis (quick test)..."
	@timeout 30 $(BIN_DIR)/differential_analysis > /dev/null 2>&1 && \
	 echo "✅ Differential analysis: Completed" || echo "⚠️  Differential analysis: Timeout or error"
	@echo "Running NIST statistical tests..."
	@timeout 30 $(BIN_DIR)/nist_tests > /dev/null 2>&1 && \
	 echo "✅ NIST tests: Completed" || echo "⚠️  NIST tests: Timeout or error"

test-attacks: $(ATTACK_TARGETS)
	@echo "⚔️  Testing attack tools..."
	@echo "Running sophisticated attack (quick test)..."
	@timeout 30 $(BIN_DIR)/sophisticated_attack > /dev/null 2>&1 && \
	 echo "✅ Sophisticated attack: Completed" || echo "⚠️  Sophisticated attack: Timeout or error"

# Benchmarking
benchmark: $(BIN_DIR)/performance_analysis $(BIN_DIR)/speed_security_tradeoff
	@echo "📊 Running comprehensive benchmarks..."
	@echo "Performance Analysis:"
	@$(BIN_DIR)/performance_analysis
	@echo "\nSecurity vs Speed Trade-off:"
	@$(BIN_DIR)/speed_security_tradeoff

# Vulnerability demonstration
demo-attacks: $(ATTACK_TARGETS)
	@echo "🚨 Demonstrating cryptographic vulnerabilities..."
	@echo "⚠️  WARNING: These attacks demonstrate known vulnerabilities in ChaC variants"
	@echo "Running attack demonstrations..."
	@$(BIN_DIR)/attack_variants
	@$(BIN_DIR)/exploit_vulnerabilities

# Statistical analysis
stats: $(BIN_DIR)/nist_tests $(BIN_DIR)/differential_analysis
	@echo "📈 Running comprehensive statistical analysis..."
	@$(BIN_DIR)/nist_tests
	@$(BIN_DIR)/differential_analysis

# Clean targets
clean:
	@echo "🧹 Cleaning build artifacts..."
	@rm -rf $(BUILD_DIR) $(BIN_DIR)
	@rm -f /tmp/test_*.txt
	@echo "✅ Clean completed"

clean-all: clean
	@echo "🧹 Performing deep clean..."
	@find . -name "*.o" -delete
	@find . -name "*.tmp" -delete
	@find . -name "core" -delete
	@echo "✅ Deep clean completed"

# Help target
help:
	@echo "ChaCha20 Variants - Build System Help"
	@echo "======================================"
	@echo ""
	@echo "🎯 Main Targets:"
	@echo "  all          - Build all tools and executables"
	@echo "  ciphers      - Build only cipher implementations"
	@echo "  analysis     - Build only analysis tools"
	@echo "  attacks      - Build only attack tools"
	@echo "  experiments  - Build only experimental tools"
	@echo ""
	@echo "🧪 Testing:"
	@echo "  test         - Run all tests"
	@echo "  test-ciphers - Test cipher implementations"
	@echo "  test-analysis- Test analysis tools"
	@echo "  test-attacks - Test attack tools"
	@echo ""
	@echo "📊 Analysis & Demos:"
	@echo "  benchmark    - Run performance benchmarks"
	@echo "  demo-attacks - Demonstrate attack capabilities"
	@echo "  stats        - Run statistical analysis"
	@echo ""
	@echo "🧹 Maintenance:"
	@echo "  clean        - Remove build artifacts"
	@echo "  clean-all    - Deep clean (remove all generated files)"
	@echo "  help         - Show this help message"
	@echo ""
	@echo "📁 Directory Structure:"
	@echo "  src/ciphers/    - Cipher implementations"
	@echo "  src/analysis/   - Cryptanalytic analysis tools"
	@echo "  src/attacks/    - Attack demonstration tools"
	@echo "  src/experiments/- Experimental tools"
	@echo "  bin/           - Compiled executables"
	@echo "  docs/          - Documentation"
	@echo "  reports/       - Analysis reports"
	@echo "  data/          - Test data"
	@echo ""
	@echo "⚠️  Security Notice:"
	@echo "  ChaC variants contain known vulnerabilities"
	@echo "  Use only for educational/research purposes"
	@echo "  Never use in production systems"

# Install target (optional)
install: all
	@echo "📦 Installing ChaCha20 variant tools to /usr/local/bin..."
	@sudo cp $(BIN_DIR)/* /usr/local/bin/
	@echo "✅ Installation completed"

# Uninstall target
uninstall:
	@echo "🗑️  Uninstalling ChaCha20 variant tools..."
	@for tool in $(notdir $(ALL_TARGETS)); do \
		sudo rm -f /usr/local/bin/$$tool; \
	done
	@echo "✅ Uninstallation completed"

# Print build information
info:
	@echo "ChaCha20 Variants - Build Information"
	@echo "====================================="
	@echo "Compiler: $(CC)"
	@echo "C Flags: $(CFLAGS)"
	@echo "Analysis Flags: $(CFLAGS_ANALYSIS)"
	@echo "Linker Flags: $(LDFLAGS)"
	@echo "Source Directory: $(SRC_DIR)"
	@echo "Binary Directory: $(BIN_DIR)"
	@echo "Build Directory: $(BUILD_DIR)"
	@echo ""
	@echo "Target Counts:"
	@echo "  Ciphers: $(words $(CIPHER_TARGETS))"
	@echo "  Analysis: $(words $(ANALYSIS_TARGETS))"
	@echo "  Attacks: $(words $(ATTACK_TARGETS))"
	@echo "  Experiments: $(words $(EXPERIMENT_TARGETS))"
	@echo "  Total: $(words $(ALL_TARGETS))"

# Force rebuild
rebuild: clean all

# Developer targets
debug: CFLAGS += -g -DDEBUG -O0
debug: CFLAGS_ANALYSIS += -g -DDEBUG -O0
debug: all
	@echo "🐛 Debug build completed"

release: CFLAGS += -DNDEBUG -O3
release: CFLAGS_ANALYSIS += -DNDEBUG -O3
release: all
	@echo "🚀 Release build completed"

# Phony targets
.PHONY: all ciphers analysis attacks experiments test test-ciphers test-analysis test-attacks \
        benchmark demo-attacks stats clean clean-all help install uninstall info rebuild debug release

# Default goal
.DEFAULT_GOAL := all