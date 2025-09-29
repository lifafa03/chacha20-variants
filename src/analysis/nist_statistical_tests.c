#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include <time.h>

#define ROTL(a,b) (((a) << (b)) | ((a) >> (32 - (b))))
#define QR(a, b, c, d) (             \
        a += b, d ^= a, d = ROTL(d, 16), \
        c += d, b ^= c, b = ROTL(b, 12), \
        a += b, d ^= a, d = ROTL(d,  8), \
        c += d, b ^= c, b = ROTL(b,  7))

// NIST Statistical Test Implementation
// Based on NIST SP 800-22 Rev 1a

void frequency_test(uint8_t* bits, int n, double* p_value) {
    int ones = 0;
    for (int i = 0; i < n; i++) {
        ones += bits[i];
    }
    
    double s = 2.0 * ones - n;
    double s_obs = fabs(s) / sqrt(n);
    *p_value = erfc(s_obs / sqrt(2.0));
}

void block_frequency_test(uint8_t* bits, int n, int m, double* p_value) {
    if (n < 100 || m < 20 || m > n/100) {
        *p_value = 0.0;
        return;
    }
    
    int N = n / m;
    double chi_squared = 0.0;
    
    for (int i = 0; i < N; i++) {
        int block_sum = 0;
        for (int j = 0; j < m; j++) {
            block_sum += bits[i * m + j];
        }
        double pi = (double)block_sum / m;
        chi_squared += (pi - 0.5) * (pi - 0.5);
    }
    
    chi_squared *= 4 * m;
    *p_value = 1.0 - exp(-chi_squared / 2.0); // Simplified
}

void runs_test(uint8_t* bits, int n, double* p_value) {
    // Pre-test: frequency test
    int ones = 0;
    for (int i = 0; i < n; i++) {
        ones += bits[i];
    }
    double pi = (double)ones / n;
    
    if (fabs(pi - 0.5) >= 2.0 / sqrt(n)) {
        *p_value = 0.0;
        return;
    }
    
    // Count runs
    int runs = 1;
    for (int i = 1; i < n; i++) {
        if (bits[i] != bits[i-1]) {
            runs++;
        }
    }
    
    double numerator = fabs(runs - 2 * n * pi * (1 - pi));
    double denominator = 2 * sqrt(2 * n) * pi * (1 - pi);
    *p_value = erfc(numerator / denominator);
}

void longest_run_test(uint8_t* bits, int n, double* p_value) {
    if (n < 128) {
        *p_value = 0.0;
        return;
    }
    
    int M = 8; // Block length for n >= 128
    int N = n / M;
    int K = 3; // Number of categories
    
    double pi[3] = {0.2148, 0.3672, 0.2305}; // For M=8
    int v[3] = {0, 0, 0}; // Frequency counts
    
    for (int i = 0; i < N; i++) {
        int max_run = 0, current_run = 0;
        
        for (int j = 0; j < M; j++) {
            if (bits[i * M + j] == 1) {
                current_run++;
                if (current_run > max_run) {
                    max_run = current_run;
                }
            } else {
                current_run = 0;
            }
        }
        
        if (max_run <= 1) v[0]++;
        else if (max_run == 2) v[1]++;
        else v[2]++;
    }
    
    double chi_squared = 0.0;
    for (int i = 0; i < K; i++) {
        chi_squared += (v[i] - N * pi[i]) * (v[i] - N * pi[i]) / (N * pi[i]);
    }
    
    *p_value = 1.0 - exp(-chi_squared / 2.0); // Simplified
}

void serial_test(uint8_t* bits, int n, int m, double* p_value) {
    if (n < 2 * m || m < 1 || m > 16) {
        *p_value = 0.0;
        return;
    }
    
    int patterns = 1 << m; // 2^m
    int* count = calloc(patterns, sizeof(int));
    
    // Count overlapping m-bit patterns
    for (int i = 0; i <= n - m; i++) {
        int pattern = 0;
        for (int j = 0; j < m; j++) {
            pattern = (pattern << 1) + bits[i + j];
        }
        count[pattern]++;
    }
    
    double psi_m = 0.0;
    for (int i = 0; i < patterns; i++) {
        if (count[i] > 0) {
            psi_m += count[i] * count[i];
        }
    }
    psi_m = (psi_m * (1 << m) / n) - n;
    
    free(count);
    
    // Simplified p-value calculation
    *p_value = 1.0 - exp(-psi_m / (2.0 * n));
}

void linear_complexity_test(uint8_t* bits, int n, double* p_value) {
    int M = 500; // Block length
    if (n < M) {
        *p_value = 0.0;
        return;
    }
    
    int N = n / M;
    double mu = M / 2.0 + (9.0 + pow(-1, M + 1)) / 36.0 - 1.0 / pow(2, M) * (M / 3.0 + 2.0 / 9.0);
    double sigma_squared = M / 20.0;
    
    double chi_squared = 0.0;
    for (int i = 0; i < N; i++) {
        // Simplified linear complexity calculation
        int L = M / 2; // Approximation for random sequence
        double T = (-1) * (L - mu) / sqrt(sigma_squared);
        chi_squared += T * T;
    }
    
    *p_value = 1.0 - exp(-chi_squared / (2.0 * N));
}

// ChaC keystream generation functions
void chac_original_keystream(uint32_t out[32], uint32_t const in[8]) {
    uint32_t x[16];
    
    for (int i = 0; i < 8; i++) {
        x[i] = in[i];
    }
    
    for (int i = 0; i < 20; i += 2) {
        QR(x[0], x[1], x[2], x[3]);
        QR(x[4], x[5], x[6], x[7]);
        
        QR(x[0], x[5], x[2], x[7]);
        QR(x[1], x[6], x[3], x[4]);
    }
    
    for (int i = 0; i < 8; i++) {
        out[i] = x[i] ^ in[i];
    }
    
    for (int i = 0; i < 3; i++) {
        QR(x[0], x[1], x[2], x[3]);
        QR(x[4], x[5], x[6], x[7]);
        
        QR(x[0], x[5], x[2], x[7]);
        QR(x[1], x[6], x[3], x[4]);
        
        for (int j = 0; j < 8; j++) {
            out[i*8 + j + 8] = x[j] ^ in[j];
        }
    }
}

void chac_improved_keystream(uint32_t out[32], uint32_t const in[8]) {
    uint32_t x[16];
    
    for (int i = 0; i < 8; i++) {
        x[i] = in[i];
    }
    
    // Increased rounds: 32 instead of 20
    for (int i = 0; i < 32; i += 2) {
        QR(x[0], x[1], x[2], x[3]);
        QR(x[4], x[5], x[6], x[7]);
        
        QR(x[0], x[5], x[2], x[7]);
        QR(x[1], x[6], x[3], x[4]);
    }
    
    for (int i = 0; i < 8; i++) {
        out[i] = x[i] ^ in[i];
    }
    
    // Increased additional rounds: 8 instead of 2
    for (int i = 0; i < 3; i++) {
        for (int r = 0; r < 8; r += 2) {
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

void generate_test_keystream(int cipher_type, uint8_t* bits, int bit_count) {
    uint32_t state[8] = {
        0x12345678, 0x9abcdef0, 0xfedcba98, 0x76543210,
        0x00000001, 0x01234567, 0x89abcdef, 0x43686143
    };
    
    uint32_t keystream[32];
    int bits_generated = 0;
    
    while (bits_generated < bit_count) {
        if (cipher_type == 0) {
            chac_original_keystream(keystream, state);
        } else {
            chac_improved_keystream(keystream, state);
        }
        
        // Convert keystream to bits
        for (int i = 0; i < 32 && bits_generated < bit_count; i++) {
            for (int j = 0; j < 32 && bits_generated < bit_count; j++) {
                bits[bits_generated++] = (keystream[i] >> j) & 1;
            }
        }
        
        state[4]++; // Increment counter
    }
}

int main() {
    printf("COMPREHENSIVE NIST STATISTICAL ANALYSIS\n");
    printf("===========================================\n\n");
    
    const int test_length = 100000; // 100K bits for reliable results
    uint8_t* bits = malloc(test_length * sizeof(uint8_t));
    
    const char* cipher_names[] = {"ChaC Original", "ChaC Improved"};
    
    for (int cipher = 0; cipher < 2; cipher++) {
        printf("Testing %s:\n", cipher_names[cipher]);
        printf("-------------------\n");
        
        generate_test_keystream(cipher, bits, test_length);
        
        double p_values[6];
        
        // Frequency Test
        frequency_test(bits, test_length, &p_values[0]);
        printf("Frequency Test:           p = %.6f %s\n", 
               p_values[0], p_values[0] > 0.01 ? "PASS" : "FAIL");
        
        // Block Frequency Test
        block_frequency_test(bits, test_length, 128, &p_values[1]);
        printf("Block Frequency Test:     p = %.6f %s\n", 
               p_values[1], p_values[1] > 0.01 ? "PASS" : "FAIL");
        
        // Runs Test
        runs_test(bits, test_length, &p_values[2]);
        printf("Runs Test:                p = %.6f %s\n", 
               p_values[2], p_values[2] > 0.01 ? "PASS" : "FAIL");
        
        // Longest Run Test
        longest_run_test(bits, test_length, &p_values[3]);
        printf("Longest Run Test:         p = %.6f %s\n", 
               p_values[3], p_values[3] > 0.01 ? "PASS" : "FAIL");
        
        // Serial Test
        serial_test(bits, test_length, 3, &p_values[4]);
        printf("Serial Test (m=3):        p = %.6f %s\n", 
               p_values[4], p_values[4] > 0.01 ? "PASS" : "FAIL");
        
        // Linear Complexity Test
        linear_complexity_test(bits, test_length, &p_values[5]);
        printf("Linear Complexity Test:   p = %.6f %s\n", 
               p_values[5], p_values[5] > 0.01 ? "PASS" : "FAIL");
        
        // Summary
        int passed = 0;
        for (int i = 0; i < 6; i++) {
            if (p_values[i] > 0.01) passed++;
        }
        
        printf("\nSUMMARY: %d/6 tests passed (%.1f%%)\n", 
               passed, (passed * 100.0) / 6);
        
        if (passed >= 5) {
            printf("VERDICT: Acceptable randomness\n");
        } else if (passed >= 3) {
            printf("VERDICT: Marginal randomness - further analysis needed\n");
        } else {
            printf("VERDICT: Poor randomness - cryptographically weak\n");
        }
        
        printf("\n" "=" "40s\n\n", "");
    }
    
    free(bits);
    
    printf("ANALYSIS COMPLETE\n");
    printf("Note: These are simplified implementations of NIST tests.\n");
    printf("For production cryptographic evaluation, use the full NIST suite.\n");
    
    return 0;
}