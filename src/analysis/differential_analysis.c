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
#define MAX_ROUNDS 20

// Structure to hold differential characteristics
typedef struct {
    uint32_t input_diff[8];
    uint32_t output_diff[8];
    double probability;
    int rounds;
} differential_t;

// Function prototypes
void chac_rounds(uint32_t state[8], int num_rounds);
void chac_keystream_partial(uint32_t out[8], uint32_t const in[8], int rounds);
void analyze_single_bit_differences(void);
void analyze_word_differences(void);
void analyze_round_propagation(void);
void find_high_probability_differentials(void);
void test_differential_uniformity(void);
void avalanche_test(void);
uint32_t hamming_weight(uint32_t x);
void print_state(uint32_t state[8], const char* label);
void print_differential(differential_t* diff);

// Partial round function for analysis
void chac_rounds(uint32_t state[8], int num_rounds) {
    for (int i = 0; i < num_rounds; i += 2) {
        // Column rounds
        QR(state[0], state[1], state[2], state[3]);
        QR(state[4], state[5], state[6], state[7]);
        
        // Diagonal rounds
        QR(state[0], state[5], state[2], state[7]);
        QR(state[1], state[6], state[3], state[4]);
    }
}

// Modified keystream function for testing specific rounds
void chac_keystream_partial(uint32_t out[8], uint32_t const in[8], int rounds) {
    uint32_t x[8];
    
    // Copy input
    for (int i = 0; i < 8; i++) {
        x[i] = in[i];
    }
    
    // Apply rounds
    chac_rounds(x, rounds);
    
    // Output (without final XOR for differential analysis)
    for (int i = 0; i < 8; i++) {
        out[i] = x[i];
    }
}

uint32_t hamming_weight(uint32_t x) {
    return __builtin_popcount(x);
}

void print_state(uint32_t state[8], const char* label) {
    printf("%s:\n", label);
    for (int i = 0; i < 8; i++) {
        printf("  [%d] = 0x%08x\n", i, state[i]);
    }
    printf("\n");
}

void print_differential(differential_t* diff) {
    printf("Differential Characteristic (Rounds: %d, Prob: 2^%.2f):\n", 
           diff->rounds, log2(diff->probability));
    
    printf("Input Difference:\n");
    for (int i = 0; i < 8; i++) {
        if (diff->input_diff[i] != 0) {
            printf("  Δin[%d] = 0x%08x (HW: %d)\n", 
                   i, diff->input_diff[i], hamming_weight(diff->input_diff[i]));
        }
    }
    
    printf("Output Difference:\n");
    for (int i = 0; i < 8; i++) {
        if (diff->output_diff[i] != 0) {
            printf("  Δout[%d] = 0x%08x (HW: %d)\n", 
                   i, diff->output_diff[i], hamming_weight(diff->output_diff[i]));
        }
    }
    printf("\n");
}

// Test 1: Single bit difference propagation
void analyze_single_bit_differences(void) {
    printf("=== SINGLE BIT DIFFERENCE ANALYSIS ===\n\n");
    
    uint32_t base_state[8] = {
        0x12345678, 0x9abcdef0, 0x11111111, 0x22222222,
        0x00000001, 0x33333333, 0x44444444, CONST
    };
    
    for (int word = 0; word < 8; word++) {
        for (int bit = 0; bit < 32; bit++) {
            uint32_t state1[8], state2[8];
            uint32_t diff_out[8];
            
            // Copy base state
            memcpy(state1, base_state, sizeof(base_state));
            memcpy(state2, base_state, sizeof(base_state));
            
            // Introduce single bit difference
            state2[word] ^= (1U << bit);
            
            // Test different round numbers
            for (int rounds = 1; rounds <= 10; rounds++) {
                uint32_t out1[8], out2[8];
                
                chac_keystream_partial(out1, state1, rounds);
                chac_keystream_partial(out2, state2, rounds);
                
                // Calculate output difference
                int total_diff_bits = 0;
                for (int i = 0; i < 8; i++) {
                    diff_out[i] = out1[i] ^ out2[i];
                    total_diff_bits += hamming_weight(diff_out[i]);
                }
                
                // Print significant differences (>1 bit changed)
                if (rounds <= 4 || total_diff_bits > 128) {
                    printf("Input diff: word[%d] bit %d, Rounds: %d, Output diff bits: %d\n",
                           word, bit, rounds, total_diff_bits);
                }
            }
        }
    }
    printf("\n");
}

// Test 2: Word-level difference analysis
void analyze_word_differences(void) {
    printf("=== WORD-LEVEL DIFFERENCE ANALYSIS ===\n\n");
    
    uint32_t base_state[8] = {
        0x12345678, 0x9abcdef0, 0x11111111, 0x22222222,
        0x00000001, 0x33333333, 0x44444444, CONST
    };
    
    // Test common difference patterns
    uint32_t test_diffs[] = {
        0x00000001, 0x80000000, 0x00000080, 0x00008000,
        0x55555555, 0xaaaaaaaa, 0x0f0f0f0f, 0xf0f0f0f0,
        0x11111111, 0x22222222, 0x44444444, 0x88888888
    };
    
    int num_tests = sizeof(test_diffs) / sizeof(test_diffs[0]);
    
    for (int word = 0; word < 7; word++) { // Skip constant word
        for (int t = 0; t < num_tests; t++) {
            uint32_t state1[8], state2[8];
            
            memcpy(state1, base_state, sizeof(base_state));
            memcpy(state2, base_state, sizeof(base_state));
            
            // Introduce word difference
            state2[word] ^= test_diffs[t];
            
            printf("Testing word[%d] XOR 0x%08x:\n", word, test_diffs[t]);
            
            for (int rounds = 1; rounds <= 8; rounds++) {
                uint32_t out1[8], out2[8];
                
                chac_keystream_partial(out1, state1, rounds);
                chac_keystream_partial(out2, state2, rounds);
                
                int total_diff_bits = 0;
                for (int i = 0; i < 8; i++) {
                    uint32_t diff = out1[i] ^ out2[i];
                    total_diff_bits += hamming_weight(diff);
                }
                
                printf("  Rounds %d: %d differing bits\n", rounds, total_diff_bits);
            }
            printf("\n");
        }
    }
}

// Test 3: Round-by-round difference propagation
void analyze_round_propagation(void) {
    printf("=== ROUND PROPAGATION ANALYSIS ===\n\n");
    
    uint32_t state1[8] = {
        0x12345678, 0x9abcdef0, 0x11111111, 0x22222222,
        0x00000001, 0x33333333, 0x44444444, CONST
    };
    
    uint32_t state2[8] = {
        0x12345678, 0x9abcdef0, 0x11111111, 0x22222222,
        0x00000001, 0x33333333, 0x44444444, CONST
    };
    
    // Introduce a specific difference
    state2[0] ^= 0x00000001; // Single bit in key
    
    printf("Tracking single bit difference in key word 0:\n\n");
    
    for (int round = 0; round <= 10; round++) {
        uint32_t temp1[8], temp2[8];
        memcpy(temp1, state1, sizeof(state1));
        memcpy(temp2, state2, sizeof(state2));
        
        if (round > 0) {
            chac_rounds(temp1, round);
            chac_rounds(temp2, round);
        }
        
        printf("After %d rounds:\n", round);
        for (int i = 0; i < 8; i++) {
            uint32_t diff = temp1[i] ^ temp2[i];
            if (diff != 0) {
                printf("  Word[%d]: 0x%08x (HW: %d)\n", i, diff, hamming_weight(diff));
            }
        }
        
        int total_bits = 0;
        for (int i = 0; i < 8; i++) {
            total_bits += hamming_weight(temp1[i] ^ temp2[i]);
        }
        printf("  Total differing bits: %d\n\n", total_bits);
    }
}

// Test 4: Search for high-probability differentials
void find_high_probability_differentials(void) {
    printf("=== HIGH-PROBABILITY DIFFERENTIAL SEARCH ===\n\n");
    
    // Test specific differential patterns that might have high probability
    differential_t candidates[] = {
        // Single bit differences in different positions
        {{0x00000001, 0, 0, 0, 0, 0, 0, 0}, {0}, 0.0, 1},
        {{0, 0x00000001, 0, 0, 0, 0, 0, 0}, {0}, 0.0, 1},
        {{0, 0, 0, 0, 0x00000001, 0, 0, 0}, {0}, 0.0, 1},
        
        // Two-bit differences
        {{0x00000003, 0, 0, 0, 0, 0, 0, 0}, {0}, 0.0, 1},
        {{0x80000001, 0, 0, 0, 0, 0, 0, 0}, {0}, 0.0, 1},
    };
    
    int num_candidates = sizeof(candidates) / sizeof(candidates[0]);
    
    for (int c = 0; c < num_candidates; c++) {
        for (int rounds = 1; rounds <= 6; rounds++) {
            candidates[c].rounds = rounds;
            
            // Test this differential with many random keys
            int trials = 10000;
            int matches = 0;
            
            for (int trial = 0; trial < trials; trial++) {
                uint32_t state1[8], state2[8];
                
                // Random base state
                for (int i = 0; i < 7; i++) {
                    state1[i] = rand();
                    state2[i] = state1[i] ^ candidates[c].input_diff[i];
                }
                state1[7] = state2[7] = CONST;
                
                uint32_t out1[8], out2[8];
                chac_keystream_partial(out1, state1, rounds);
                chac_keystream_partial(out2, state2, rounds);
                
                // Check if output difference matches (for this we'll just count any specific pattern)
                uint32_t out_diff[8];
                int significant_diff = 0;
                for (int i = 0; i < 8; i++) {
                    out_diff[i] = out1[i] ^ out2[i];
                    if (hamming_weight(out_diff[i]) <= 2) { // Low Hamming weight output
                        significant_diff++;
                    }
                }
                
                if (significant_diff >= 6) { // Most words have low Hamming weight
                    matches++;
                    if (matches == 1) { // Store first occurrence
                        memcpy(candidates[c].output_diff, out_diff, sizeof(out_diff));
                    }
                }
            }
            
            candidates[c].probability = (double)matches / trials;
            
            if (candidates[c].probability > 0.001) { // Report if probability > 2^-10
                printf("Found differential with probability %f (2^%.2f):\n", 
                       candidates[c].probability, log2(candidates[c].probability));
                print_differential(&candidates[c]);
            }
        }
    }
}

// Test 5: Differential uniformity test
void test_differential_uniformity(void) {
    printf("=== DIFFERENTIAL UNIFORMITY TEST ===\n\n");
    
    // Test how uniformly differences propagate through the S-box-like operations
    // Focus on the quarter-round function
    
    uint32_t diff_counts[256] = {0}; // Count occurrences of each 8-bit output difference
    
    printf("Testing quarter-round differential uniformity:\n");
    
    for (uint32_t a = 0; a < 256; a++) {
        for (uint32_t input_diff = 1; input_diff < 256; input_diff++) {
            uint32_t a1 = a;
            uint32_t a2 = a ^ input_diff;
            uint32_t b1 = 0x12345678, b2 = 0x12345678;
            uint32_t c1 = 0x9abcdef0, c2 = 0x9abcdef0;
            uint32_t d1 = 0x11111111, d2 = 0x11111111;
            
            // Apply one quarter-round
            QR(a1, b1, c1, d1);
            QR(a2, b2, c2, d2);
            
            uint32_t output_diff = (a1 ^ a2) & 0xFF; // Look at lowest 8 bits
            diff_counts[output_diff]++;
        }
    }
    
    // Analyze distribution
    double expected = (255.0 * 256.0) / 256.0; // Expected count for uniform distribution
    double max_bias = 0.0;
    int max_bias_diff = 0;
    
    for (int i = 0; i < 256; i++) {
        double bias = abs((int)(diff_counts[i] - expected)) / expected;
        if (bias > max_bias) {
            max_bias = bias;
            max_bias_diff = i;
        }
    }
    
    printf("Maximum bias in differential uniformity: %.4f at difference 0x%02x\n", 
           max_bias, max_bias_diff);
    printf("Expected count: %.1f, Actual count: %d\n\n", expected, diff_counts[max_bias_diff]);
}

// Test 6: Avalanche effect test
void avalanche_test(void) {
    printf("=== AVALANCHE EFFECT TEST ===\n\n");
    
    const int num_tests = 1000;
    double avalanche_ratios[MAX_ROUNDS/2];
    
    for (int rounds = 1; rounds <= MAX_ROUNDS/2; rounds++) {
        int total_flips = 0;
        int total_bits = 0;
        
        for (int test = 0; test < num_tests; test++) {
            uint32_t state1[8], state2[8];
            
            // Random state
            for (int i = 0; i < 7; i++) {
                state1[i] = rand();
            }
            state1[7] = CONST;
            
            // Copy and flip one random bit
            memcpy(state2, state1, sizeof(state1));
            int flip_word = rand() % 7;
            int flip_bit = rand() % 32;
            state2[flip_word] ^= (1U << flip_bit);
            
            // Apply rounds
            uint32_t out1[8], out2[8];
            chac_keystream_partial(out1, state1, rounds * 2);
            chac_keystream_partial(out2, state2, rounds * 2);
            
            // Count bit differences
            for (int i = 0; i < 8; i++) {
                total_flips += hamming_weight(out1[i] ^ out2[i]);
                total_bits += 32;
            }
        }
        
        avalanche_ratios[rounds-1] = (double)total_flips / total_bits;
        printf("Rounds: %2d, Avalanche ratio: %.4f (ideal: 0.5)\n", 
               rounds * 2, avalanche_ratios[rounds-1]);
    }
    printf("\n");
}

int main(void) {
    srand(time(NULL));
    
    printf("DIFFERENTIAL CRYPTANALYSIS OF CHAC CIPHER\n");
    printf("==========================================\n\n");
    
    printf("This analysis examines the resistance of the modified ChaC cipher\n");
    printf("to differential cryptanalysis attacks.\n\n");
    
    // Run all tests
    analyze_single_bit_differences();
    analyze_word_differences();
    analyze_round_propagation();
    find_high_probability_differentials();
    test_differential_uniformity();
    avalanche_test();
    
    printf("=== ANALYSIS COMPLETE ===\n");
    printf("Review the results above to assess the differential properties\n");
    printf("of the ChaC cipher compared to standard cryptographic requirements.\n");
    
    return 0;
}
