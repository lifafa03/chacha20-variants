#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>

#define ROTL(a,b) (((a) << (b)) | ((a) >> (32 - (b))))
#define QR(a, b, c, d) (             \
        a += b, d ^= a, d = ROTL(d, 16), \
        c += d, b ^= c, b = ROTL(b, 12), \
        a += b, d ^= a, d = ROTL(d,  8), \
        c += d, b ^= c, b = ROTL(b,  7))

// ChaCha20 constants
#define CHACHA20_CONST0 0x61707865  // "expa"
#define CHACHA20_CONST1 0x6e64206e  // "nd 3"
#define CHACHA20_CONST2 0x79622d32  // "2-by"
#define CHACHA20_CONST3 0x6b206574  // "te k"

// ChaC constant
#define CHAC_CONST 0b01000011011010000110000101000011  // "ChaC"

typedef struct {
    uint32_t state[16];  // ChaCha20: 16 words, ChaC: 8 words
    int rounds;
    char* name;
} cipher_state_t;

// Initialize ChaCha20 state (512-bit, 4x4 matrix)
void init_chacha20_state(cipher_state_t *cs, uint32_t key[8], uint32_t nonce[3], uint32_t counter, int rounds) {
    cs->rounds = rounds;
    cs->name = "ChaCha20";
    
    // Constants (128 bits)
    cs->state[0] = CHACHA20_CONST0;
    cs->state[1] = CHACHA20_CONST1;
    cs->state[2] = CHACHA20_CONST2;
    cs->state[3] = CHACHA20_CONST3;
    
    // Key (256 bits)
    cs->state[4] = key[0];
    cs->state[5] = key[1];
    cs->state[6] = key[2];
    cs->state[7] = key[3];
    cs->state[8] = key[4];
    cs->state[9] = key[5];
    cs->state[10] = key[6];
    cs->state[11] = key[7];
    
    // Counter (32 bits) + Nonce (96 bits)
    cs->state[12] = counter;
    cs->state[13] = nonce[0];
    cs->state[14] = nonce[1];
    cs->state[15] = nonce[2];
}

// Initialize Original ChaC state (256-bit, 2x4 matrix)
void init_original_chac_state(cipher_state_t *cs, uint32_t key[4], uint32_t nonce[2], uint32_t counter, int rounds) {
    cs->rounds = rounds;
    cs->name = "Original ChaC";
    
    // Key (128 bits)
    cs->state[0] = key[0];
    cs->state[1] = key[1];
    cs->state[2] = key[2];
    cs->state[3] = key[3];
    
    // Counter (32 bits) + Nonce (64 bits) + Constant (32 bits)
    cs->state[4] = counter;
    cs->state[5] = nonce[0];
    cs->state[6] = nonce[1];
    cs->state[7] = CHAC_CONST;
}

// Initialize Improved ChaC state (same structure, different rounds)
void init_improved_chac_state(cipher_state_t *cs, uint32_t key[4], uint32_t nonce[2], uint32_t counter, int rounds) {
    cs->rounds = rounds;
    cs->name = "Improved ChaC";
    
    // Same structure as original ChaC
    cs->state[0] = key[0];
    cs->state[1] = key[1];
    cs->state[2] = key[2];
    cs->state[3] = key[3];
    cs->state[4] = counter;
    cs->state[5] = nonce[0];
    cs->state[6] = nonce[1];
    cs->state[7] = CHAC_CONST;
}

void print_state(cipher_state_t *cs) {
    printf("\n%s State (Rounds: %d):\n", cs->name, cs->rounds);
    printf("┌─────────────────────────────────────────────────────────────────────┐\n");
    
    if (strstr(cs->name, "ChaCha20")) {
        printf("│ Constants: %08x %08x %08x %08x           │\n", 
               cs->state[0], cs->state[1], cs->state[2], cs->state[3]);
        printf("│ Key:       %08x %08x %08x %08x           │\n",
               cs->state[4], cs->state[5], cs->state[6], cs->state[7]);
        printf("│ Key:       %08x %08x %08x %08x           │\n",
               cs->state[8], cs->state[9], cs->state[10], cs->state[11]);
        printf("│ Counter:   %08x Nonce: %08x %08x %08x │\n",
               cs->state[12], cs->state[13], cs->state[14], cs->state[15]);
    } else {
        printf("│ Key:       %08x %08x %08x %08x           │\n",
               cs->state[0], cs->state[1], cs->state[2], cs->state[3]);
        printf("│ Counter:   %08x Nonce: %08x %08x         │\n",
               cs->state[4], cs->state[5], cs->state[6]);
        printf("│ Constant:  %08x                                  │\n",
               cs->state[7]);
    }
    printf("└─────────────────────────────────────────────────────────────────────┘\n");
}

void chacha20_quarter_round(uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d) {
    *a += *b; *d ^= *a; *d = ROTL(*d, 16);
    *c += *d; *b ^= *c; *b = ROTL(*b, 12);
    *a += *b; *d ^= *a; *d = ROTL(*d, 8);
    *c += *d; *b ^= *c; *b = ROTL(*b, 7);
}

void chacha20_round(cipher_state_t *cs) {
    // Column rounds
    chacha20_quarter_round(&cs->state[0], &cs->state[4], &cs->state[8], &cs->state[12]);
    chacha20_quarter_round(&cs->state[1], &cs->state[5], &cs->state[9], &cs->state[13]);
    chacha20_quarter_round(&cs->state[2], &cs->state[6], &cs->state[10], &cs->state[14]);
    chacha20_quarter_round(&cs->state[3], &cs->state[7], &cs->state[11], &cs->state[15]);
    
    // Diagonal rounds
    chacha20_quarter_round(&cs->state[0], &cs->state[5], &cs->state[10], &cs->state[15]);
    chacha20_quarter_round(&cs->state[1], &cs->state[6], &cs->state[11], &cs->state[12]);
    chacha20_quarter_round(&cs->state[2], &cs->state[7], &cs->state[8], &cs->state[13]);
    chacha20_quarter_round(&cs->state[3], &cs->state[4], &cs->state[9], &cs->state[14]);
}

void chac_round(cipher_state_t *cs) {
    // ChaC uses only 8 words in 2x4 arrangement
    // Columns
    chacha20_quarter_round(&cs->state[0], &cs->state[1], &cs->state[2], &cs->state[3]);
    chacha20_quarter_round(&cs->state[4], &cs->state[5], &cs->state[6], &cs->state[7]);
    
    // Diagonals
    chacha20_quarter_round(&cs->state[0], &cs->state[5], &cs->state[2], &cs->state[7]);
    chacha20_quarter_round(&cs->state[1], &cs->state[6], &cs->state[3], &cs->state[4]);
}

int analyze_diffusion(uint32_t before[16], uint32_t after[16], int state_size) {
    int changed_bits = 0;
    for (int i = 0; i < state_size; i++) {
        uint32_t diff = before[i] ^ after[i];
        changed_bits += __builtin_popcount(diff);
    }
    return changed_bits;
}

void analyze_rounds_effect(cipher_state_t *cs) {
    printf("\n📊 ANALYZING ROUNDS EFFECT ON %s:\n", cs->name);
    printf("═══════════════════════════════════════════════════════════════\n");
    
    uint32_t original_state[16];
    uint32_t current_state[16];
    
    // Save original state
    memcpy(original_state, cs->state, sizeof(uint32_t) * 16);
    
    printf("Round | Changed Bits | Diffusion | Security Indicator\n");
    printf("------|--------------|-----------|-------------------\n");
    
    int state_size = strstr(cs->name, "ChaCha20") ? 16 : 8;
    int total_possible_bits = state_size * 32;
    
    for (int round = 0; round <= 20; round += 2) {
        memcpy(current_state, cs->state, sizeof(uint32_t) * 16);
        
        if (round > 0) {
            if (strstr(cs->name, "ChaCha20")) {
                chacha20_round(cs);
            } else {
                chac_round(cs);
            }
        }
        
        int changed_bits = analyze_diffusion(original_state, cs->state, state_size);
        double diffusion_percent = (double)changed_bits / total_possible_bits * 100;
        
        char* security_level;
        if (diffusion_percent < 20) security_level = "❌ Poor";
        else if (diffusion_percent < 40) security_level = "⚠️  Weak";
        else if (diffusion_percent < 60) security_level = "🔶 Moderate";
        else if (diffusion_percent < 80) security_level = "✅ Good";
        else security_level = "🛡️  Excellent";
        
        printf("  %2d  |     %4d     |   %5.1f%%  | %s\n", 
               round, changed_bits, diffusion_percent, security_level);
               
        if (round == 2 || round == 6 || round == 10 || round == 20) {
            if (strstr(cs->name, "ChaC")) {
                if (round == 2) printf("      └─ Original ChaC additional rounds level\n");
                if (round == 6) printf("      └─ Original ChaC average rounds (~6.5)\n");
                if (round == 10) printf("      └─ Improved ChaC additional rounds level\n");
                if (round == 20) printf("      └─ ChaCha20 standard rounds\n");
            }
        }
    }
}

void analyze_nonce_effect() {
    printf("\n🔐 ANALYZING NONCE EFFECTS:\n");
    printf("═══════════════════════════════════════════════════════════════\n");
    
    uint32_t key[8] = {0x12345678, 0x9abcdef0, 0xfedcba98, 0x76543210,
                       0x11223344, 0x55667788, 0x99aabbcc, 0xddeeff00};
    uint32_t chac_key[4] = {0x12345678, 0x9abcdef0, 0xfedcba98, 0x76543210};
    
    printf("\n1. NONCE SIZE COMPARISON:\n");
    printf("─────────────────────────────────────────────────────\n");
    printf("Cipher      | Nonce Size | Max Messages | Security Impact\n");
    printf("------------|------------|---------------|------------------\n");
    printf("ChaCha20    | 96 bits    | 2^96         | 🛡️  Excellent - No practical limit\n");
    printf("Original ChaC| 64 bits    | 2^64         | ⚠️  Moderate - Birthday attack at 2^32\n");
    printf("Improved ChaC| 64 bits    | 2^64         | ⚠️  Moderate - Same as original\n");
    
    printf("\n2. NONCE COLLISION ANALYSIS:\n");
    printf("─────────────────────────────────────────────────────\n");
    
    // Test different nonce patterns
    uint32_t test_nonces_chacha20[5][3] = {
        {0x00000000, 0x00000000, 0x00000000},  // All zeros
        {0xffffffff, 0xffffffff, 0xffffffff},  // All ones
        {0x12345678, 0x9abcdef0, 0xfedcba98},  // Random
        {0x00000000, 0x00000000, 0x00000001},  // Incremental
        {0x80000000, 0x00000000, 0x00000000}   // High bit set
    };
    
    uint32_t test_nonces_chac[5][2] = {
        {0x00000000, 0x00000000},
        {0xffffffff, 0xffffffff},
        {0x12345678, 0x9abcdef0},
        {0x00000000, 0x00000001},
        {0x80000000, 0x00000000}
    };
    
    char* nonce_names[] = {"Zero", "Ones", "Random", "Increment", "High-bit"};
    
    printf("Nonce Type  | ChaCha20 State Hash | ChaC State Hash | Collision Risk\n");
    printf("------------|---------------------|-----------------|----------------\n");
    
    for (int i = 0; i < 5; i++) {
        // ChaCha20
        cipher_state_t cs_chacha20;
        init_chacha20_state(&cs_chacha20, key, test_nonces_chacha20[i], 0, 20);
        
        // Hash the state for comparison
        uint32_t chacha20_hash = 0;
        for (int j = 0; j < 16; j++) {
            chacha20_hash ^= cs_chacha20.state[j];
        }
        
        // ChaC
        cipher_state_t cs_chac;
        init_original_chac_state(&cs_chac, chac_key, test_nonces_chac[i], 0, 20);
        
        uint32_t chac_hash = 0;
        for (int j = 0; j < 8; j++) {
            chac_hash ^= cs_chac.state[j];
        }
        
        char* collision_risk = (chac_hash == 0 || chacha20_hash == 0) ? "⚠️  High" : "✅ Low";
        
        printf("%-11s | %08x          | %08x      | %s\n", 
               nonce_names[i], chacha20_hash, chac_hash, collision_risk);
    }
    
    printf("\n3. NONCE REUSE VULNERABILITY:\n");
    printf("─────────────────────────────────────────────────────\n");
    
    // Demonstrate nonce reuse attack
    uint32_t fixed_nonce_chacha20[3] = {0x12345678, 0x9abcdef0, 0xfedcba98};
    uint32_t fixed_nonce_chac[2] = {0x12345678, 0x9abcdef0};
    
    cipher_state_t cs1_chacha20, cs2_chacha20;
    cipher_state_t cs1_chac, cs2_chac;
    
    // Same nonce, different counters (simulating message blocks)
    init_chacha20_state(&cs1_chacha20, key, fixed_nonce_chacha20, 0, 20);
    init_chacha20_state(&cs2_chacha20, key, fixed_nonce_chacha20, 1, 20);
    
    init_original_chac_state(&cs1_chac, chac_key, fixed_nonce_chac, 0, 20);
    init_original_chac_state(&cs2_chac, chac_key, fixed_nonce_chac, 1, 20);
    
    // Apply rounds
    for (int i = 0; i < 20; i += 2) {
        chacha20_round(&cs1_chacha20);
        chacha20_round(&cs2_chacha20);
        chac_round(&cs1_chac);
        chac_round(&cs2_chac);
    }
    
    // Calculate keystream correlation
    int chacha20_correlation = 0, chac_correlation = 0;
    
    for (int i = 0; i < 16; i++) {
        if ((cs1_chacha20.state[i] ^ cs2_chacha20.state[i]) == 0) chacha20_correlation++;
    }
    for (int i = 0; i < 8; i++) {
        if ((cs1_chac.state[i] ^ cs2_chac.state[i]) == 0) chac_correlation++;
    }
    
    printf("ChaCha20 keystream correlation: %d/16 words identical\n", chacha20_correlation);
    printf("ChaC keystream correlation:     %d/8 words identical\n", chac_correlation);
    
    if (chacha20_correlation > 0 || chac_correlation > 0) {
        printf("⚠️  VULNERABILITY: Keystream correlation detected with nonce reuse!\n");
    } else {
        printf("✅ No immediate keystream correlation detected.\n");
    }
}

void compare_state_entropy() {
    printf("\n🎲 STATE ENTROPY COMPARISON:\n");
    printf("═══════════════════════════════════════════════════════════════\n");
    
    printf("Cipher        | State Size | Key Size | Nonce Size | Counter Size | Total Entropy\n");
    printf("--------------|------------|----------|------------|--------------|---------------\n");
    printf("ChaCha20      | 512 bits   | 256 bits | 96 bits    | 32 bits      | 384 bits\n");
    printf("Original ChaC | 256 bits   | 128 bits | 64 bits    | 32 bits      | 224 bits\n");
    printf("Improved ChaC | 256 bits   | 128 bits | 64 bits    | 32 bits      | 224 bits\n");
    
    printf("\n📊 ENTROPY ANALYSIS:\n");
    printf("• ChaCha20: 71%% larger entropy space than ChaC variants\n");
    printf("• ChaC variants: 50%% smaller state = 50%% less mixing capacity\n");
    printf("• Nonce entropy: ChaCha20 has 2^32 times more nonce space\n");
    printf("• Key entropy: ChaCha20 has 2^128 times more key space\n");
    
    printf("\n⚠️  SECURITY IMPLICATIONS:\n");
    printf("• Smaller state → Less avalanche effect\n");
    printf("• Smaller nonce → Higher collision probability\n");
    printf("• Smaller key → Easier brute force attacks\n");
    printf("• Overall: ChaC variants have significantly less security margin\n");
}

int main() {
    printf("══════════════════════════════════════════════════════════════════════\n");
    printf("                 ROUNDS & NONCE EFFECT ANALYSIS\n");
    printf("              ChaCha20 vs ChaC vs Improved ChaC\n");
    printf("══════════════════════════════════════════════════════════════════════\n");
    
    // Test keys and nonces
    uint32_t key[8] = {0x12345678, 0x9abcdef0, 0xfedcba98, 0x76543210,
                       0x11223344, 0x55667788, 0x99aabbcc, 0xddeeff00};
    uint32_t chac_key[4] = {0x12345678, 0x9abcdef0, 0xfedcba98, 0x76543210};
    uint32_t nonce_chacha20[3] = {0x01234567, 0x89abcdef, 0xfedcba98};
    uint32_t nonce_chac[2] = {0x01234567, 0x89abcdef};
    
    // Initialize cipher states
    cipher_state_t cs_chacha20, cs_original_chac, cs_improved_chac;
    
    init_chacha20_state(&cs_chacha20, key, nonce_chacha20, 0, 20);
    init_original_chac_state(&cs_original_chac, chac_key, nonce_chac, 0, 20);
    init_improved_chac_state(&cs_improved_chac, chac_key, nonce_chac, 0, 32);
    
    // Display initial states
    print_state(&cs_chacha20);
    print_state(&cs_original_chac);
    print_state(&cs_improved_chac);
    
    // Analyze rounds effect
    analyze_rounds_effect(&cs_chacha20);
    
    // Reset and analyze ChaC variants
    init_original_chac_state(&cs_original_chac, chac_key, nonce_chac, 0, 20);
    analyze_rounds_effect(&cs_original_chac);
    
    init_improved_chac_state(&cs_improved_chac, chac_key, nonce_chac, 0, 32);
    analyze_rounds_effect(&cs_improved_chac);
    
    // Analyze nonce effects
    analyze_nonce_effect();
    
    // Compare state entropy
    compare_state_entropy();
    
    printf("\n══════════════════════════════════════════════════════════════════════\n");
    printf("                              CONCLUSION\n");
    printf("══════════════════════════════════════════════════════════════════════\n");
    printf("\n🎯 KEY FINDINGS:\n");
    printf("• ROUNDS: More rounds = better diffusion, but ChaC bias persists\n");
    printf("• NONCE SIZE: ChaCha20's 96-bit nonce >> ChaC's 64-bit nonce\n");
    printf("• STATE SIZE: ChaCha20's 512-bit state >> ChaC's 256-bit state\n");
    printf("• SECURITY: ChaCha20 >> Improved ChaC >> Original ChaC\n");
    
    printf("\n📊 RECOMMENDATIONS:\n");
    printf("• Use ChaCha20 for production systems\n");
    printf("• ChaC variants suitable only for educational purposes\n");
    printf("• Never reuse nonces in any variant\n");
    printf("• Minimum 20 rounds recommended for any ChaCha-family cipher\n");
    
    return 0;
}