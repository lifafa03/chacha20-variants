#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#define ROTL(a,b) (((a) << (b)) | ((a) >> (32 - (b))))

// Mini-ChaC: Extremely simplified for educational purposes
typedef struct {
    uint32_t state[4];  // Only 128-bit state
    char* name;
} mini_cipher_t;

void mini_quarter_round(uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d) {
    *a += *b; *d ^= *a; *d = ROTL(*d, 16);
    *c += *d; *b ^= *c; *b = ROTL(*b, 12);
    *a += *b; *d ^= *a; *d = ROTL(*d, 8);
    *c += *d; *b ^= *c; *b = ROTL(*b, 7);
}

void print_mini_state(mini_cipher_t *mc) {
    printf("\n%s State (128-bit):\n", mc->name);
    printf("┌─────────────────────────────────────────────┐\n");
    printf("│ %08x %08x %08x %08x │\n", 
           mc->state[0], mc->state[1], mc->state[2], mc->state[3]);
    printf("└─────────────────────────────────────────────┘\n");
}

void init_mini_chac(mini_cipher_t *mc, uint32_t key[2], uint32_t nonce, uint32_t counter) {
    mc->name = "Mini-ChaC";
    mc->state[0] = key[0];      // 64-bit key
    mc->state[1] = key[1];
    mc->state[2] = counter;      // 32-bit counter
    mc->state[3] = nonce;        // 32-bit nonce
}

void mini_chac_encrypt(mini_cipher_t *mc, uint8_t *data, size_t len, int rounds) {
    uint32_t keystream[4];
    
    for (size_t i = 0; i < len; i += 16) {
        // Copy state for keystream generation
        memcpy(keystream, mc->state, sizeof(keystream));
        
        // Apply rounds (very few for mini version)
        for (int r = 0; r < rounds/2; r++) {
            mini_quarter_round(&keystream[0], &keystream[1], &keystream[2], &keystream[3]);
        }
        
        // XOR with data
        uint8_t *ks_bytes = (uint8_t*)keystream;
        for (int j = 0; j < 16 && i + j < len; j++) {
            data[i + j] ^= ks_bytes[j];
        }
        
        // Increment counter
        mc->state[2]++;
    }
}

int test_mini_chac_security(int rounds) {
    printf("\n🔍 TESTING MINI-CHAC SECURITY (Rounds: %d)\n", rounds);
    printf("─────────────────────────────────────────────────────\n");
    
    uint32_t key[2] = {0x12345678, 0x9abcdef0};
    uint32_t nonce = 0x01234567;
    uint32_t counter = 0;
    
    mini_cipher_t mc;
    init_mini_chac(&mc, key, nonce, counter);
    
    print_mini_state(&mc);
    
    // Test 1: Avalanche effect
    uint32_t state1[4], state2[4];
    memcpy(state1, mc.state, sizeof(state1));
    memcpy(state2, mc.state, sizeof(state2));
    
    // Flip one bit in key
    state2[0] ^= 1;
    
    // Apply rounds
    for (int r = 0; r < rounds/2; r++) {
        mini_quarter_round(&state1[0], &state1[1], &state1[2], &state1[3]);
        mini_quarter_round(&state2[0], &state2[1], &state2[2], &state2[3]);
    }
    
    // Count different bits
    int changed_bits = 0;
    for (int i = 0; i < 4; i++) {
        changed_bits += __builtin_popcount(state1[i] ^ state2[i]);
    }
    
    double avalanche = changed_bits / 128.0;
    printf("Avalanche effect: %d/128 bits (%.1f%%)\n", changed_bits, avalanche * 100);
    
    // Test 2: Basic encryption/decryption
    char message[] = "Hello, Mini-ChaC! This is a test message for our tiny cipher.";
    size_t msg_len = strlen(message);
    
    printf("\nOriginal:  %s\n", message);
    
    // Encrypt
    mini_chac_encrypt(&mc, (uint8_t*)message, msg_len, rounds);
    printf("Encrypted: ");
    for (size_t i = 0; i < msg_len; i++) {
        printf("%02x", (uint8_t)message[i]);
    }
    printf("\n");
    
    // Reset cipher state
    init_mini_chac(&mc, key, nonce, counter);
    
    // Decrypt
    mini_chac_encrypt(&mc, (uint8_t*)message, msg_len, rounds);
    printf("Decrypted: %s\n", message);
    
    // Test 3: Key recovery attempt (brute force on reduced key space)
    printf("\n🔓 BRUTE FORCE ATTACK SIMULATION\n");
    
    uint32_t secret_key[2] = {0x1234, 0x5678}; // Reduced to 16-bit each for demo
    mini_cipher_t secret_mc;
    init_mini_chac(&secret_mc, secret_key, nonce, 0);
    
    char plaintext[] = "ATTACK";
    char ciphertext[sizeof(plaintext)];
    strcpy(ciphertext, plaintext);
    
    mini_chac_encrypt(&secret_mc, (uint8_t*)ciphertext, strlen(ciphertext), rounds);
    
    printf("Trying to recover key from ciphertext...\n");
    
    clock_t start = clock();
    int attempts = 0;
    
    // Try different keys (limited search space for demo)
    for (uint32_t k1 = 0x1000; k1 <= 0x1FFF && attempts < 10000; k1++) {
        for (uint32_t k2 = 0x5000; k2 <= 0x5FFF && attempts < 10000; k2++) {
            attempts++;
            
            uint32_t test_key[2] = {k1, k2};
            mini_cipher_t test_mc;
            init_mini_chac(&test_mc, test_key, nonce, 0);
            
            char test_plain[sizeof(plaintext)];
            strcpy(test_plain, ciphertext);
            mini_chac_encrypt(&test_mc, (uint8_t*)test_plain, strlen(test_plain), rounds);
            
            if (strcmp(test_plain, plaintext) == 0) {
                clock_t end = clock();
                double time_taken = ((double)(end - start)) / CLOCKS_PER_SEC;
                
                printf("✅ Key recovered! k1=%04x, k2=%04x\n", k1, k2);
                printf("   Attempts: %d\n", attempts);
                printf("   Time: %.3f seconds\n", time_taken);
                printf("   Rate: %.0f keys/second\n", attempts / time_taken);
                return 1; // Success
            }
        }
    }
    
    clock_t end = clock();
    double time_taken = ((double)(end - start)) / CLOCKS_PER_SEC;
    printf("❌ Key not recovered after %d attempts (%.3f seconds)\n", attempts, time_taken);
    
    return 0; // Failed
}

void compare_state_sizes() {
    printf("\n📊 COMPARING DIFFERENT STATE SIZES\n");
    printf("═══════════════════════════════════════════════════════════\n");
    
    printf("Cipher Variant     │ State │ Key   │ Nonce │ Counter │ Security\n");
    printf("───────────────────┼───────┼───────┼───────┼─────────┼──────────\n");
    printf("Mini-ChaC (demo)   │ 128b  │  64b  │  32b  │   32b   │ ❌ Broken\n");
    printf("ChaC               │ 256b  │ 128b  │  64b  │   32b   │ ⚠️ Weak\n");
    printf("ChaCha20           │ 512b  │ 256b  │  96b  │   32b   │ 🛡️ Strong\n");
    printf("Extended Variant   │ 768b  │ 384b  │ 128b  │   32b   │ 🛡️ Overkill\n");
    
    printf("\n💡 Key Insights:\n");
    printf("• Mini-ChaC: Educational only - easily broken\n");
    printf("• Key space directly affects brute force resistance\n");
    printf("• Nonce size affects collision probability\n");
    printf("• State size limits maximum security regardless of rounds\n");
}

void educational_recommendations() {
    printf("\n📚 EDUCATIONAL RECOMMENDATIONS\n");
    printf("═══════════════════════════════════════════════════════════\n");
    
    printf("🎯 NEXT EXPERIMENTS TO TRY:\n\n");
    
    printf("1. **Implement Different ARX Operations:**\n");
    printf("   - Replace rotations with shifts\n");
    printf("   - Try different addition moduli\n");
    printf("   - Test XOR with constants\n\n");
    
    printf("2. **Build Attack Tools:**\n");
    printf("   - Implement linear cryptanalysis\n");
    printf("   - Create differential attack finder\n");
    printf("   - Build cube attack tester\n\n");
    
    printf("3. **Performance Analysis:**\n");
    printf("   - Compare different implementations\n");
    printf("   - Measure memory usage patterns\n");
    printf("   - Test hardware acceleration\n\n");
    
    printf("4. **Side-Channel Analysis:**\n");
    printf("   - Simulate timing attacks\n");
    printf("   - Model power consumption\n");
    printf("   - Test fault injection\n\n");
    
    printf("5. **Advanced Cryptanalysis:**\n");
    printf("   - Algebraic attacks\n");
    printf("   - Related-key attacks\n");
    printf("   - Distinguishing attacks\n\n");
    
    printf("🔬 LEARNING OBJECTIVES:\n");
    printf("• Understand how parameter choices affect security\n");
    printf("• See the relationship between theory and practice\n");
    printf("• Learn to evaluate cryptographic constructions\n");
    printf("• Develop intuition for cipher design trade-offs\n\n");
    
    printf("⚠️ IMPORTANT REMINDERS:\n");
    printf("• Never use educational ciphers in production\n");
    printf("• Always validate security claims experimentally\n");
    printf("• Security margins are crucial in real systems\n");
    printf("• Simple attacks often work on poorly designed ciphers\n");
}

int main() {
    printf("═══════════════════════════════════════════════════════════════════════\n");
    printf("                           MINI-CHAC EXPERIMENT\n");
    printf("              Educational Cipher for Hands-on Cryptanalysis\n");
    printf("═══════════════════════════════════════════════════════════════════════\n");
    
    srand(time(NULL));
    
    // Test different round counts
    int round_counts[] = {2, 4, 8, 16};
    int num_tests = sizeof(round_counts) / sizeof(round_counts[0]);
    
    for (int i = 0; i < num_tests; i++) {
        test_mini_chac_security(round_counts[i]);
    }
    
    compare_state_sizes();
    educational_recommendations();
    
    printf("\n═══════════════════════════════════════════════════════════════════════\n");
    printf("                                SUMMARY\n");
    printf("═══════════════════════════════════════════════════════════════════════\n");
    printf("\n🎯 EXPERIMENT CONCLUSIONS:\n");
    printf("• Mini-ChaC demonstrates fundamental concepts but is completely insecure\n");
    printf("• State size is the most critical factor in cipher security\n");
    printf("• Even educational ciphers can encrypt/decrypt correctly\n");
    printf("• Brute force attacks become feasible with small key spaces\n");
    printf("• Round count helps but cannot overcome structural weaknesses\n");
    
    printf("\n🚀 CONTINUE EXPLORING:\n");
    printf("• Try implementing your own cipher variant\n");
    printf("• Build automated attack tools\n");
    printf("• Test against standard cryptanalysis techniques\n");
    printf("• Compare with established ciphers like ChaCha20\n");
    
    return 0;
}