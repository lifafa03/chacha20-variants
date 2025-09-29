#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <math.h>

#define ROTL(a,b) (((a) << (b)) | ((a) >> (32 - (b))))
#define QR(a, b, c, d) (             \
        a += b, d ^= a, d = ROTL(d, 16), \
        c += d, b ^= c, b = ROTL(b, 12), \
        a += b, d ^= a, d = ROTL(d,  8), \
        c += d, b ^= c, b = ROTL(b,  7))

// ChaC constants
#define CONST 0b01000011011010000110000101000011
#define ORIGINAL_ROUNDS 20
#define ORIGINAL_ADDITIONAL_ROUNDS 2
#define IMPROVED_INITIAL_ROUNDS 32
#define IMPROVED_ADDITIONAL_ROUNDS 8

typedef struct {
    uint32_t key[4];
    uint32_t nonce[2];
    uint32_t counter;
} chac_state_t;

void original_chac_keystream(uint32_t out[32], uint32_t const in[8]) {
    uint32_t x[16];
    
    // Copy input to working state
    for (int i = 0; i < 8; i++) {
        x[i] = in[i];
    }
    
    // First keystream: 20 rounds
    for (int i = 0; i < ORIGINAL_ROUNDS; i += 2) {
        QR(x[0], x[1], x[2], x[3]);
        QR(x[4], x[5], x[6], x[7]);
        QR(x[0], x[5], x[2], x[7]);
        QR(x[1], x[6], x[3], x[4]);
    }
    
    for (int i = 0; i < 8; i++) {
        out[i] = x[i] ^ in[i];
    }
    
    // Subsequent keystreams: only 2 rounds each (VULNERABLE!)
    for (int i = 0; i < 3; i++) {
        for (int r = 0; r < ORIGINAL_ADDITIONAL_ROUNDS; r += 2) {
            QR(x[0], x[1], x[2], x[3]);
            QR(x[4], x[5], x[6], x[7]);
            QR(x[0], x[5], x[2], x[7]);
            QR(x[1], x[6], x[3], x[4]);
        }
        
        for (int j = 0; j < 8; j++) {
            out[i*8 + j + 8] = x[j] ^ in[j];
        }
    }
}

void improved_chac_keystream(uint32_t out[32], uint32_t const in[8]) {
    uint32_t x[16];
    
    // Copy input to working state
    for (int i = 0; i < 8; i++) {
        x[i] = in[i];
    }
    
    // First keystream: 32 rounds
    for (int i = 0; i < IMPROVED_INITIAL_ROUNDS; i += 2) {
        QR(x[0], x[1], x[2], x[3]);
        QR(x[4], x[5], x[6], x[7]);
        QR(x[0], x[5], x[2], x[7]);
        QR(x[1], x[6], x[3], x[4]);
    }
    
    for (int i = 0; i < 8; i++) {
        out[i] = x[i] ^ in[i];
    }
    
    // Subsequent keystreams: 8 rounds each (much better!)
    for (int i = 0; i < 3; i++) {
        for (int r = 0; r < IMPROVED_ADDITIONAL_ROUNDS; r += 2) {
            QR(x[0], x[1], x[2], x[3]);
            QR(x[4], x[5], x[6], x[7]);
            QR(x[0], x[5], x[2], x[7]);
            QR(x[1], x[6], x[3], x[4]);
        }
        
        for (int j = 0; j < 8; j++) {
            out[i*8 + j + 8] = x[j] ^ in[j];
        }
    }
}

void setup_chac_state(chac_state_t *state, uint32_t key[4], uint32_t nonce[2], uint32_t counter) {
    memcpy(state->key, key, 4 * sizeof(uint32_t));
    memcpy(state->nonce, nonce, 2 * sizeof(uint32_t));
    state->counter = counter;
}

void generate_block(uint32_t block[8], chac_state_t *state) {
    block[0] = state->key[0];
    block[1] = state->key[1];
    block[2] = state->key[2];
    block[3] = state->key[3];
    block[4] = state->counter;
    block[5] = state->nonce[0];
    block[6] = state->nonce[1];
    block[7] = CONST;
}

// Attack 1: Differential Cryptanalysis
int differential_attack_original(int num_samples) {
    printf("\n🗡️  ATTACK 1: DIFFERENTIAL CRYPTANALYSIS ON ORIGINAL ChaC\n");
    printf("═══════════════════════════════════════════════════════════\n");
    
    chac_state_t state;
    uint32_t key[4] = {0x12345678, 0x9abcdef0, 0xfedcba98, 0x76543210};
    uint32_t nonce[2] = {0x11111111, 0x22222222};
    
    int bias_count = 0;
    int total_bits = 0;
    
    printf("Testing differential bias with %d samples...\n", num_samples);
    
    for (int sample = 0; sample < num_samples; sample++) {
        setup_chac_state(&state, key, nonce, sample);
        
        uint32_t block[8];
        uint32_t keystream[32];
        
        generate_block(block, &state);
        original_chac_keystream(keystream, block);
        
        // Analyze differential bias in keystream
        for (int i = 8; i < 32; i++) { // Focus on vulnerable additional rounds
            uint32_t word = keystream[i];
            for (int bit = 0; bit < 32; bit++) {
                int bit_val = (word >> bit) & 1;
                if (bit_val == 1) bias_count++;
                total_bits++;
            }
        }
        
        if (sample % 1000 == 0 && sample > 0) {
            double current_bias = (double)bias_count / total_bits;
            printf("Sample %d: Bias = %.3f%% (Expected: 50%%, Actual deviation: %.1f%%)\n", 
                   sample, current_bias * 100, fabs(current_bias - 0.5) * 100);
        }
    }
    
    double final_bias = (double)bias_count / total_bits;
    double deviation = fabs(final_bias - 0.5) * 100;
    
    printf("\n📊 RESULTS:\n");
    printf("Total bits analyzed: %d\n", total_bits);
    printf("Bias detected: %.3f%% (should be 50%%)\n", final_bias * 100);
    printf("Deviation from random: %.2f%%\n", deviation);
    
    if (deviation > 2.0) {
        printf("🚨 ATTACK SUCCESS: Significant bias detected (>2%% deviation)!\n");
        printf("💡 This bias can be exploited to distinguish ChaC from random data.\n");
        return 1;
    } else {
        printf("✅ No significant bias detected.\n");
        return 0;
    }
}

int differential_attack_improved(int num_samples) {
    printf("\n🛡️  ATTACK 1: DIFFERENTIAL CRYPTANALYSIS ON IMPROVED ChaC\n");
    printf("════════════════════════════════════════════════════════════\n");
    
    chac_state_t state;
    uint32_t key[4] = {0x12345678, 0x9abcdef0, 0xfedcba98, 0x76543210};
    uint32_t nonce[2] = {0x11111111, 0x22222222};
    
    int bias_count = 0;
    int total_bits = 0;
    
    printf("Testing differential bias with %d samples...\n", num_samples);
    
    for (int sample = 0; sample < num_samples; sample++) {
        setup_chac_state(&state, key, nonce, sample);
        
        uint32_t block[8];
        uint32_t keystream[32];
        
        generate_block(block, &state);
        improved_chac_keystream(keystream, block);
        
        // Analyze differential bias in keystream
        for (int i = 8; i < 32; i++) { // Focus on additional rounds
            uint32_t word = keystream[i];
            for (int bit = 0; bit < 32; bit++) {
                int bit_val = (word >> bit) & 1;
                if (bit_val == 1) bias_count++;
                total_bits++;
            }
        }
        
        if (sample % 1000 == 0 && sample > 0) {
            double current_bias = (double)bias_count / total_bits;
            printf("Sample %d: Bias = %.3f%% (Expected: 50%%, Deviation: %.1f%%)\n", 
                   sample, current_bias * 100, fabs(current_bias - 0.5) * 100);
        }
    }
    
    double final_bias = (double)bias_count / total_bits;
    double deviation = fabs(final_bias - 0.5) * 100;
    
    printf("\n📊 RESULTS:\n");
    printf("Total bits analyzed: %d\n", total_bits);
    printf("Bias detected: %.3f%% (should be 50%%)\n", final_bias * 100);
    printf("Deviation from random: %.2f%%\n", deviation);
    
    if (deviation > 2.0) {
        printf("🚨 ATTACK SUCCESS: Significant bias detected (>2%% deviation)!\n");
        printf("💡 This bias can be exploited to distinguish ChaC from random data.\n");
        return 1;
    } else {
        printf("✅ Attack failed: No significant bias detected.\n");
        printf("💪 More rounds successfully mask the differential bias.\n");
        return 0;
    }
}

// Attack 2: Keystream Distinguisher
int distinguisher_attack_original(int num_tests) {
    printf("\n🔍 ATTACK 2: KEYSTREAM DISTINGUISHER ON ORIGINAL ChaC\n");
    printf("═══════════════════════════════════════════════════════\n");
    
    printf("Attempting to distinguish ChaC keystream from random data...\n");
    
    chac_state_t state;
    uint32_t key[4] = {0xdeadbeef, 0xcafebabe, 0x12345678, 0x87654321};
    uint32_t nonce[2] = {0xaaaa0000, 0x0000bbbb};
    
    int chac_identified = 0;
    int random_identified = 0;
    
    for (int test = 0; test < num_tests; test++) {
        setup_chac_state(&state, key, nonce, test);
        
        uint32_t block[8];
        uint32_t chac_stream[32];
        uint32_t random_stream[32];
        
        // Generate ChaC keystream
        generate_block(block, &state);
        original_chac_keystream(chac_stream, block);
        
        // Generate random data
        for (int i = 0; i < 32; i++) {
            random_stream[i] = rand();
        }
        
        // Simple statistical test: count bit transitions
        int chac_transitions = 0, random_transitions = 0;
        
        for (int i = 8; i < 31; i++) { // Focus on vulnerable additional rounds
            uint32_t chac_xor = chac_stream[i] ^ chac_stream[i+1];
            uint32_t rand_xor = random_stream[i] ^ random_stream[i+1];
            
            chac_transitions += __builtin_popcount(chac_xor);
            random_transitions += __builtin_popcount(rand_xor);
        }
        
        // ChaC should show patterns due to weak rounds
        if (chac_transitions < 15 * 23) chac_identified++; // Threshold based on expected transitions
        if (random_transitions >= 15 * 23) random_identified++;
    }
    
    double chac_accuracy = (double)chac_identified / num_tests;
    double random_accuracy = (double)random_identified / num_tests;
    double overall_accuracy = (chac_accuracy + random_accuracy) / 2.0;
    
    printf("\n📊 DISTINGUISHER RESULTS:\n");
    printf("ChaC correctly identified: %d/%d (%.1f%%)\n", chac_identified, num_tests, chac_accuracy * 100);
    printf("Random correctly identified: %d/%d (%.1f%%)\n", random_identified, num_tests, random_accuracy * 100);
    printf("Overall accuracy: %.1f%%\n", overall_accuracy * 100);
    
    if (overall_accuracy > 0.6) {
        printf("🚨 ATTACK SUCCESS: Can distinguish ChaC from random (>60%% accuracy)!\n");
        return 1;
    } else {
        printf("✅ Attack failed: Cannot reliably distinguish from random.\n");
        return 0;
    }
}

int distinguisher_attack_improved(int num_tests) {
    printf("\n🔍 ATTACK 2: KEYSTREAM DISTINGUISHER ON IMPROVED ChaC\n");
    printf("════════════════════════════════════════════════════════\n");
    
    printf("Attempting to distinguish improved ChaC keystream from random data...\n");
    
    chac_state_t state;
    uint32_t key[4] = {0xdeadbeef, 0xcafebabe, 0x12345678, 0x87654321};
    uint32_t nonce[2] = {0xaaaa0000, 0x0000bbbb};
    
    int chac_identified = 0;
    int random_identified = 0;
    
    for (int test = 0; test < num_tests; test++) {
        setup_chac_state(&state, key, nonce, test);
        
        uint32_t block[8];
        uint32_t chac_stream[32];
        uint32_t random_stream[32];
        
        // Generate improved ChaC keystream
        generate_block(block, &state);
        improved_chac_keystream(chac_stream, block);
        
        // Generate random data
        for (int i = 0; i < 32; i++) {
            random_stream[i] = rand();
        }
        
        // Same statistical test
        int chac_transitions = 0, random_transitions = 0;
        
        for (int i = 8; i < 31; i++) {
            uint32_t chac_xor = chac_stream[i] ^ chac_stream[i+1];
            uint32_t rand_xor = random_stream[i] ^ random_stream[i+1];
            
            chac_transitions += __builtin_popcount(chac_xor);
            random_transitions += __builtin_popcount(rand_xor);
        }
        
        // More rounds make patterns harder to detect
        if (chac_transitions < 15 * 23) chac_identified++;
        if (random_transitions >= 15 * 23) random_identified++;
    }
    
    double chac_accuracy = (double)chac_identified / num_tests;
    double random_accuracy = (double)random_identified / num_tests;
    double overall_accuracy = (chac_accuracy + random_accuracy) / 2.0;
    
    printf("\n📊 DISTINGUISHER RESULTS:\n");
    printf("ChaC correctly identified: %d/%d (%.1f%%)\n", chac_identified, num_tests, chac_accuracy * 100);
    printf("Random correctly identified: %d/%d (%.1f%%)\n", random_identified, num_tests, random_accuracy * 100);
    printf("Overall accuracy: %.1f%%\n", overall_accuracy * 100);
    
    if (overall_accuracy > 0.6) {
        printf("🚨 ATTACK SUCCESS: Can distinguish improved ChaC from random (>60%% accuracy)!\n");
        return 1;
    } else {
        printf("✅ Attack failed: Cannot reliably distinguish from random.\n");
        printf("💪 Additional rounds provide better security.\n");
        return 0;
    }
}

// Attack 3: Related-Key Attack (simplified)
int related_key_attack_original() {
    printf("\n🔑 ATTACK 3: RELATED-KEY ATTACK ON ORIGINAL ChaC\n");
    printf("═══════════════════════════════════════════════════\n");
    
    printf("Testing related-key vulnerability with weak rounds...\n");
    
    chac_state_t state1, state2;
    uint32_t key1[4] = {0x12345678, 0x9abcdef0, 0xfedcba98, 0x76543210};
    uint32_t key2[4] = {0x12345679, 0x9abcdef0, 0xfedcba98, 0x76543210}; // 1-bit difference
    uint32_t nonce[2] = {0x00000000, 0x00000000};
    
    setup_chac_state(&state1, key1, nonce, 0);
    setup_chac_state(&state2, key2, nonce, 0);
    
    uint32_t block1[8], block2[8];
    uint32_t stream1[32], stream2[32];
    
    generate_block(block1, &state1);
    generate_block(block2, &state2);
    
    original_chac_keystream(stream1, block1);
    original_chac_keystream(stream2, block2);
    
    // Analyze differences in subsequent keystreams (vulnerable part)
    int total_diff_bits = 0;
    int expected_diff_bits = 0;
    
    for (int i = 8; i < 32; i++) { // Focus on weak additional rounds
        uint32_t diff = stream1[i] ^ stream2[i];
        int diff_bits = __builtin_popcount(diff);
        total_diff_bits += diff_bits;
        expected_diff_bits += 16; // Expected ~50% bits different
    }
    
    double diff_ratio = (double)total_diff_bits / expected_diff_bits;
    
    printf("\n📊 RELATED-KEY ANALYSIS:\n");
    printf("Expected different bits: %d\n", expected_diff_bits);
    printf("Actual different bits: %d\n", total_diff_bits);
    printf("Difference ratio: %.3f (should be ~1.0 for secure cipher)\n", diff_ratio);
    
    if (diff_ratio < 0.7 || diff_ratio > 1.3) {
        printf("🚨 ATTACK SUCCESS: Abnormal key-difference propagation detected!\n");
        printf("💡 Related keys produce predictable differences.\n");
        return 1;
    } else {
        printf("✅ Attack failed: Key differences propagate normally.\n");
        return 0;
    }
}

int main() {
    printf("══════════════════════════════════════════════════════════════════════\n");
    printf("                    ChaC CIPHER ATTACK DEMONSTRATION\n");
    printf("        Testing both Original ChaC and Improved ChaC variants\n");
    printf("══════════════════════════════════════════════════════════════════════\n");
    
    srand(time(NULL));
    
    int original_vulnerabilities = 0;
    int improved_vulnerabilities = 0;
    
    printf("\n🎯 TARGET: ORIGINAL ChaC (6.5 average rounds)\n");
    printf("Expected: Multiple vulnerabilities due to insufficient rounds\n");
    printf("─────────────────────────────────────────────────────────────────────\n");
    
    // Attack original ChaC
    original_vulnerabilities += differential_attack_original(5000);
    original_vulnerabilities += distinguisher_attack_original(1000);
    original_vulnerabilities += related_key_attack_original();
    
    printf("\n🎯 TARGET: IMPROVED ChaC (14.0 average rounds)\n");
    printf("Expected: Fewer vulnerabilities due to increased rounds\n");
    printf("─────────────────────────────────────────────────────────────────────\n");
    
    // Attack improved ChaC
    improved_vulnerabilities += differential_attack_improved(5000);
    improved_vulnerabilities += distinguisher_attack_improved(1000);
    
    // Summary
    printf("\n══════════════════════════════════════════════════════════════════════\n");
    printf("                            ATTACK SUMMARY\n");
    printf("══════════════════════════════════════════════════════════════════════\n");
    
    printf("\n📊 VULNERABILITY COUNT:\n");
    printf("Original ChaC:  %d/3 attacks successful (%.0f%%)\n", 
           original_vulnerabilities, (original_vulnerabilities / 3.0) * 100);
    printf("Improved ChaC:  %d/2 attacks successful (%.0f%%)\n", 
           improved_vulnerabilities, (improved_vulnerabilities / 2.0) * 100);
    
    printf("\n🎯 CONCLUSION:\n");
    if (original_vulnerabilities > improved_vulnerabilities) {
        printf("✅ IMPROVEMENT CONFIRMED: Increased rounds significantly improve security!\n");
        printf("💪 Original ChaC is much more vulnerable than the improved version.\n");
        printf("🔒 Recommendation: Use improved version or ChaCha20 for actual security.\n");
    } else {
        printf("⚠️  Both versions show similar vulnerability levels.\n");
        printf("🔍 More sophisticated attacks may be needed to see the difference.\n");
    }
    
    printf("\n⚠️  EDUCATIONAL PURPOSE ONLY - DO NOT USE FOR ACTUAL ENCRYPTION!\n");
    printf("══════════════════════════════════════════════════════════════════════\n");
    
    return 0;
}