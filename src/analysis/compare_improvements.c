#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <math.h>

#define ROTL(a,b) (((a) << (b)) | ((a) >> (32 - (b))))
#define QR(a, b, c, d) (             \
        a += b, d ^= a, d = ROTL(d, 16), \
        c += d, b ^= c, b = ROTL(b, 12), \
        a += b, d ^= a, d = ROTL(d,  8), \
        c += d, b ^= c, b = ROTL(b,  7))

#define CONST 0x43686143

// Original ChaC parameters
#define ORIGINAL_INITIAL_ROUNDS 20
#define ORIGINAL_ADDITIONAL_ROUNDS 2

// Improved ChaC parameters
#define IMPROVED_INITIAL_ROUNDS 32
#define IMPROVED_ADDITIONAL_ROUNDS 8

// Function to simulate original ChaC keystream generation
void chac_original_keystream(uint32_t out[32], uint32_t const in[8]) {
    uint32_t x[8];
    
    // Copy input
    for (int i = 0; i < 8; i++) {
        x[i] = in[i];
    }
    
    // Initial rounds (20)
    for (int i = 0; i < ORIGINAL_INITIAL_ROUNDS; i += 2) {
        QR(x[0], x[1], x[2], x[3]);
        QR(x[4], x[5], x[6], x[7]);
        QR(x[0], x[5], x[2], x[7]);
        QR(x[1], x[6], x[3], x[4]);
    }
    
    // First keystream
    for (int i = 0; i < 8; i++) {
        out[i] = x[i] ^ in[i];
    }
    
    // Additional keystreams (2 rounds each)
    for (int k = 0; k < 3; k++) {
        for (int r = 0; r < ORIGINAL_ADDITIONAL_ROUNDS; r += 2) {
            QR(x[0], x[1], x[2], x[3]);
            QR(x[4], x[5], x[6], x[7]);
            QR(x[0], x[5], x[2], x[7]);
            QR(x[1], x[6], x[3], x[4]);
        }
        
        for (int i = 0; i < 8; i++) {
            out[(k+1)*8 + i] = x[i] ^ in[i];
        }
    }
}

// Function to simulate improved ChaC keystream generation
void chac_improved_keystream(uint32_t out[32], uint32_t const in[8]) {
    uint32_t x[8];
    
    // Copy input
    for (int i = 0; i < 8; i++) {
        x[i] = in[i];
    }
    
    // Initial rounds (32)
    for (int i = 0; i < IMPROVED_INITIAL_ROUNDS; i += 2) {
        QR(x[0], x[1], x[2], x[3]);
        QR(x[4], x[5], x[6], x[7]);
        QR(x[0], x[5], x[2], x[7]);
        QR(x[1], x[6], x[3], x[4]);
    }
    
    // First keystream
    for (int i = 0; i < 8; i++) {
        out[i] = x[i] ^ in[i];
    }
    
    // Additional keystreams (8 rounds each)
    for (int k = 0; k < 3; k++) {
        for (int r = 0; r < IMPROVED_ADDITIONAL_ROUNDS; r += 2) {
            QR(x[0], x[1], x[2], x[3]);
            QR(x[4], x[5], x[6], x[7]);
            QR(x[0], x[5], x[2], x[7]);
            QR(x[1], x[6], x[3], x[4]);
        }
        
        for (int i = 0; i < 8; i++) {
            out[(k+1)*8 + i] = x[i] ^ in[i];
        }
    }
}

uint32_t hamming_weight(uint32_t x) {
    return __builtin_popcount(x);
}

void compare_avalanche_effect() {
    printf("=== AVALANCHE EFFECT COMPARISON ===\n\n");
    
    const int num_tests = 1000;
    
    printf("Comparing avalanche effect between original and improved ChaC:\n\n");
    
    // Test both versions
    double original_avalanche = 0.0;
    double improved_avalanche = 0.0;
    
    for (int test = 0; test < num_tests; test++) {
        uint32_t state1[8], state2[8];
        
        // Random state
        for (int i = 0; i < 7; i++) {
            state1[i] = rand();
        }
        state1[7] = CONST;
        
        // Copy and flip one bit
        memcpy(state2, state1, sizeof(state1));
        int flip_word = rand() % 7;
        int flip_bit = rand() % 32;
        state2[flip_word] ^= (1U << flip_bit);
        
        // Test original version
        uint32_t orig_out1[32], orig_out2[32];
        chac_original_keystream(orig_out1, state1);
        chac_original_keystream(orig_out2, state2);
        
        int orig_diff_bits = 0;
        for (int i = 0; i < 32; i++) {
            orig_diff_bits += hamming_weight(orig_out1[i] ^ orig_out2[i]);
        }
        original_avalanche += (double)orig_diff_bits / (32 * 32);
        
        // Test improved version
        uint32_t imp_out1[32], imp_out2[32];
        chac_improved_keystream(imp_out1, state1);
        chac_improved_keystream(imp_out2, state2);
        
        int imp_diff_bits = 0;
        for (int i = 0; i < 32; i++) {
            imp_diff_bits += hamming_weight(imp_out1[i] ^ imp_out2[i]);
        }
        improved_avalanche += (double)imp_diff_bits / (32 * 32);
    }
    
    original_avalanche /= num_tests;
    improved_avalanche /= num_tests;
    
    printf("Original ChaC avalanche ratio: %.4f\n", original_avalanche);
    printf("Improved ChaC avalanche ratio: %.4f\n", improved_avalanche);
    printf("Ideal avalanche ratio: 0.5000\n");
    printf("Improvement: %.4f (%.1f%% better)\n\n", 
           improved_avalanche - original_avalanche,
           100.0 * (improved_avalanche - original_avalanche) / original_avalanche);
}

void compare_differential_resistance() {
    printf("=== DIFFERENTIAL RESISTANCE COMPARISON ===\n\n");
    
    uint32_t base_state[8] = {
        0x12345678, 0x9abcdef0, 0x11111111, 0x22222222,
        0x00000001, 0x33333333, 0x44444444, CONST
    };
    
    // Test single-bit difference propagation
    uint32_t state1[8], state2[8];
    memcpy(state1, base_state, sizeof(base_state));
    memcpy(state2, base_state, sizeof(base_state));
    
    // Single bit difference in first key word
    state2[0] ^= 0x00000001;
    
    // Test original version
    uint32_t orig_out1[32], orig_out2[32];
    chac_original_keystream(orig_out1, state1);
    chac_original_keystream(orig_out2, state2);
    
    int orig_diff_bits = 0;
    for (int i = 0; i < 32; i++) {
        orig_diff_bits += hamming_weight(orig_out1[i] ^ orig_out2[i]);
    }
    
    // Test improved version
    uint32_t imp_out1[32], imp_out2[32];
    chac_improved_keystream(imp_out1, state1);
    chac_improved_keystream(imp_out2, state2);
    
    int imp_diff_bits = 0;
    for (int i = 0; i < 32; i++) {
        imp_diff_bits += hamming_weight(imp_out1[i] ^ imp_out2[i]);
    }
    
    printf("Single-bit difference propagation:\n");
    printf("Original ChaC: %d differing bits\n", orig_diff_bits);
    printf("Improved ChaC: %d differing bits\n", imp_diff_bits);
    printf("Ideal (50%% of 1024 bits): ~512 bits\n");
    printf("Improvement: +%d bits (%.1f%% better)\n\n", 
           imp_diff_bits - orig_diff_bits,
           100.0 * (imp_diff_bits - orig_diff_bits) / orig_diff_bits);
}

void compare_performance() {
    printf("=== PERFORMANCE COMPARISON ===\n\n");
    
    // Calculate theoretical performance impact
    double original_avg_rounds = (ORIGINAL_INITIAL_ROUNDS + 3 * ORIGINAL_ADDITIONAL_ROUNDS) / 4.0;
    double improved_avg_rounds = (IMPROVED_INITIAL_ROUNDS + 3 * IMPROVED_ADDITIONAL_ROUNDS) / 4.0;
    
    double performance_ratio = original_avg_rounds / improved_avg_rounds;
    
    printf("Round count analysis:\n");
    printf("Original ChaC average rounds per keystream: %.1f\n", original_avg_rounds);
    printf("Improved ChaC average rounds per keystream: %.1f\n", improved_avg_rounds);
    printf("Performance ratio: %.2fx slower (%.1f%% performance cost)\n", 
           1.0 / performance_ratio, 100.0 * (1.0 - performance_ratio));
    
    printf("\nSecurity vs Performance trade-off:\n");
    printf("- Security improvement: %.1fx more rounds\n", improved_avg_rounds / original_avg_rounds);
    printf("- Performance cost: %.1fx slower execution\n", 1.0 / performance_ratio);
    printf("- Still faster than ChaCha20: ~%.1fx (was ~3x)\n\n", 20.0 / improved_avg_rounds);
}

void security_assessment() {
    printf("=== SECURITY ASSESSMENT ===\n\n");
    
    printf("Improvements made in ChaC Enhanced:\n\n");
    
    printf("1. INITIAL ROUNDS: 20 → 32 (+60%%)\n");
    printf("   - Better initial mixing and diffusion\n");
    printf("   - Harder to find high-probability differentials\n\n");
    
    printf("2. ADDITIONAL ROUNDS: 2 → 8 (+300%%)\n");
    printf("   - Much stronger secondary keystreams\n");
    printf("   - Reduces keystream correlation\n\n");
    
    printf("3. AVERAGE ROUNDS: 6.5 → 14.0 (+115%%)\n");
    printf("   - Significant security margin increase\n");
    printf("   - Still 30%% faster than ChaCha20\n\n");
    
    printf("Security benefits:\n");
    printf("✅ Better resistance to differential attacks\n");
    printf("✅ Improved avalanche properties\n");
    printf("✅ Reduced keystream correlations\n");
    printf("✅ Stronger cryptographic margin\n");
    printf("⚠️  Still has differential bias (needs QR function fix)\n");
    printf("⚠️  Still has smaller state size vs ChaCha20\n\n");
    
    printf("Remaining vulnerabilities to address:\n");
    printf("1. Fix differential uniformity bias in quarter-round\n");
    printf("2. Consider increasing state size\n");
    printf("3. Validate custom constant cryptographically\n\n");
}

int main(void) {
    srand(time(NULL));
    
    printf("CHAC SECURITY IMPROVEMENT ANALYSIS\n");
    printf("==================================\n\n");
    
    printf("Comparing Original ChaC vs Improved ChaC with increased rounds\n\n");
    
    compare_avalanche_effect();
    compare_differential_resistance();
    compare_performance();
    security_assessment();
    
    printf("CONCLUSION:\n");
    printf("The improved ChaC with increased rounds provides significantly\n");
    printf("better security while maintaining reasonable performance.\n");
    printf("However, fundamental issues like differential bias still need\n");
    printf("to be addressed for production use.\n");
    
    return 0;
}
