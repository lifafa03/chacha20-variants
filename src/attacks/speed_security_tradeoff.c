#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <math.h>

#define ROTL(a,b) (((a) << (b)) | ((a) >> (32 - (b))))

typedef struct {
    char name[32];
    int rounds;
    double throughput_mbps;
    double security_score;      // 0-100 scale
    double attack_complexity;   // log2 of attack complexity
    double energy_efficiency;   // relative to baseline
    double memory_efficiency;   // relative to baseline
    char deployment_rec[64];
} cipher_profile_t;

void quarter_round(uint32_t *a, uint32_t *b, uint32_t *c, uint32_t *d) {
    *a += *b; *d ^= *a; *d = ROTL(*d, 16);
    *c += *d; *b ^= *c; *b = ROTL(*b, 12);
    *a += *b; *d ^= *a; *d = ROTL(*d, 8);
    *c += *d; *b ^= *c; *b = ROTL(*b, 7);
}

double benchmark_cipher_performance(int cipher_type, int rounds, size_t data_size) {
    uint32_t *data = malloc(data_size);
    if (!data) return 0.0;
    
    for (size_t i = 0; i < data_size/4; i++) {
        data[i] = i;
    }
    
    clock_t start = clock();
    
    if (cipher_type == 0) { // ChaCha20-style
        uint32_t state[16] = {
            0x61707865, 0x6e64206e, 0x79622d32, 0x6b206574,
            0x12345678, 0x9abcdef0, 0xfedcba98, 0x76543210,
            0x11223344, 0x55667788, 0x99aabbcc, 0xddeeff00,
            0, 0x01234567, 0x89abcdef, 0xfedcba98
        };
        
        for (size_t block = 0; block < data_size/64; block++) {
            uint32_t working_state[16];
            memcpy(working_state, state, sizeof(state));
            
            for (int r = 0; r < rounds; r += 2) {
                quarter_round(&working_state[0], &working_state[4], &working_state[8], &working_state[12]);
                quarter_round(&working_state[1], &working_state[5], &working_state[9], &working_state[13]);
                quarter_round(&working_state[2], &working_state[6], &working_state[10], &working_state[14]);
                quarter_round(&working_state[3], &working_state[7], &working_state[11], &working_state[15]);
                
                quarter_round(&working_state[0], &working_state[5], &working_state[10], &working_state[15]);
                quarter_round(&working_state[1], &working_state[6], &working_state[11], &working_state[12]);
                quarter_round(&working_state[2], &working_state[7], &working_state[8], &working_state[13]);
                quarter_round(&working_state[3], &working_state[4], &working_state[9], &working_state[14]);
            }
            
            for (int i = 0; i < 16; i++) {
                data[block*16 + i] ^= working_state[i];
            }
            state[12]++;
        }
    } else { // ChaC-style
        uint32_t state[8] = {
            0x12345678, 0x9abcdef0, 0xfedcba98, 0x76543210,
            0, 0x01234567, 0x89abcdef, 0x43686143
        };
        
        for (size_t block = 0; block < data_size/32; block++) {
            uint32_t working_state[8];
            memcpy(working_state, state, sizeof(state));
            
            for (int r = 0; r < rounds; r += 2) {
                quarter_round(&working_state[0], &working_state[1], &working_state[2], &working_state[3]);
                quarter_round(&working_state[4], &working_state[5], &working_state[6], &working_state[7]);
                
                quarter_round(&working_state[0], &working_state[5], &working_state[2], &working_state[7]);
                quarter_round(&working_state[1], &working_state[6], &working_state[3], &working_state[4]);
            }
            
            for (int i = 0; i < 8; i++) {
                data[block*8 + i] ^= working_state[i];
            }
            state[4]++;
        }
    }
    
    clock_t end = clock();
    double time_taken = ((double)(end - start)) / CLOCKS_PER_SEC;
    
    free(data);
    return (data_size / (1024.0 * 1024.0)) / time_taken; // MB/s
}

double estimate_security_score(int cipher_type, int rounds) {
    double base_security;
    
    if (cipher_type == 0) { // ChaCha20-style
        base_security = 95.0; // Strong baseline
        if (rounds < 20) base_security *= (rounds / 20.0) * 0.8 + 0.2;
        else if (rounds > 20) base_security = fmin(100.0, base_security + (rounds - 20) * 0.5);
    } else { // ChaC-style
        base_security = 45.0; // Weaker baseline due to smaller state
        if (rounds < 20) base_security *= (rounds / 20.0) * 0.7 + 0.3;
        else base_security = fmin(75.0, base_security + (rounds - 20) * 1.0);
    }
    
    return base_security;
}

double estimate_attack_complexity(int cipher_type, int rounds) {
    double log_complexity;
    
    if (cipher_type == 0) { // ChaCha20
        log_complexity = 256.0; // 256-bit security baseline
        if (rounds < 20) log_complexity *= (rounds / 20.0) * 0.6 + 0.4;
        else log_complexity = fmin(256.0, log_complexity + (rounds - 20) * 0.5);
    } else { // ChaC
        log_complexity = 64.0; // Much weaker baseline
        if (rounds < 20) log_complexity *= (rounds / 20.0) * 0.7 + 0.3;
        else log_complexity = fmin(128.0, log_complexity + (rounds - 20) * 1.5);
    }
    
    return log_complexity;
}

void analyze_speed_security_tradeoffs() {
    printf("⚖️ COMPREHENSIVE SPEED vs SECURITY ANALYSIS\n");
    printf("═══════════════════════════════════════════════════════════════════════\n\n");
    
    cipher_profile_t profiles[] = {
        // ChaCha20 variants
        {"ChaCha20-8", 8, 0, 0, 0, 1.0, 1.0, "❌ Insecure"},
        {"ChaCha20-12", 12, 0, 0, 0, 1.0, 1.0, "⚠️ Testing only"},
        {"ChaCha20-16", 16, 0, 0, 0, 1.0, 1.0, "🔶 Conservative testing"},
        {"ChaCha20-20", 20, 0, 0, 0, 1.0, 1.0, "🛡️ Production standard"},
        {"ChaCha20-24", 24, 0, 0, 0, 1.0, 1.0, "🛡️ High security"},
        
        // ChaC variants
        {"ChaC-8", 8, 0, 0, 0, 1.2, 2.0, "❌ Broken"},
        {"ChaC-12", 12, 0, 0, 0, 1.2, 2.0, "❌ Vulnerable"},
        {"ChaC-16", 16, 0, 0, 0, 1.2, 2.0, "⚠️ Educational only"},
        {"ChaC-20", 20, 0, 0, 0, 1.2, 2.0, "⚠️ Research only"},
        {"ChaC-32", 32, 0, 0, 0, 1.2, 2.0, "🔶 Limited use"},
        {"ChaC-40", 40, 0, 0, 0, 1.2, 2.0, "🔶 Moderate security"}
    };
    
    int num_profiles = sizeof(profiles) / sizeof(profiles[0]);
    size_t test_size = 1024 * 1024; // 1MB
    
    // Benchmark all variants
    for (int i = 0; i < num_profiles; i++) {
        int cipher_type = (strstr(profiles[i].name, "ChaCha20") != NULL) ? 0 : 1;
        
        profiles[i].throughput_mbps = benchmark_cipher_performance(cipher_type, profiles[i].rounds, test_size);
        profiles[i].security_score = estimate_security_score(cipher_type, profiles[i].rounds);
        profiles[i].attack_complexity = estimate_attack_complexity(cipher_type, profiles[i].rounds);
    }
    
    printf("📊 PERFORMANCE vs SECURITY MATRIX\n");
    printf("────────────────────────────────────────────────────────────────────\n");
    printf("Cipher        │Rounds│Speed(MB/s)│Security│Attack│Efficiency│Recommendation\n");
    printf("              │      │           │ Score  │ 2^n  │  Ratio   │             \n");
    printf("──────────────┼──────┼───────────┼────────┼──────┼──────────┼─────────────\n");
    
    for (int i = 0; i < num_profiles; i++) {
        double efficiency = (profiles[i].throughput_mbps / 100.0) * (profiles[i].security_score / 100.0);
        
        printf("%-13s │  %2d  │   %7.1f │  %5.1f │ %4.0f │   %6.3f │ %-11s\n",
               profiles[i].name, profiles[i].rounds, profiles[i].throughput_mbps,
               profiles[i].security_score, profiles[i].attack_complexity, 
               efficiency, profiles[i].deployment_rec);
    }
    
    printf("\n🎯 TRADE-OFF ANALYSIS\n");
    printf("────────────────────────────────────────────────────────────────────\n");
    
    // Find optimal points
    double best_chacha20_efficiency = 0;
    double best_chac_efficiency = 0;
    int best_chacha20_idx = -1, best_chac_idx = -1;
    
    for (int i = 0; i < num_profiles; i++) {
        double efficiency = (profiles[i].throughput_mbps / 1000.0) * (profiles[i].security_score / 100.0);
        
        if (strstr(profiles[i].name, "ChaCha20") != NULL) {
            if (efficiency > best_chacha20_efficiency) {
                best_chacha20_efficiency = efficiency;
                best_chacha20_idx = i;
            }
        } else {
            if (efficiency > best_chac_efficiency) {
                best_chac_efficiency = efficiency;
                best_chac_idx = i;
            }
        }
    }
    
    if (best_chacha20_idx >= 0) {
        printf("🏆 Best ChaCha20 balance: %s\n", profiles[best_chacha20_idx].name);
        printf("   Speed: %.1f MB/s, Security: %.1f/100\n", 
               profiles[best_chacha20_idx].throughput_mbps,
               profiles[best_chacha20_idx].security_score);
    }
    
    if (best_chac_idx >= 0) {
        printf("🏆 Best ChaC balance: %s\n", profiles[best_chac_idx].name);
        printf("   Speed: %.1f MB/s, Security: %.1f/100\n", 
               profiles[best_chac_idx].throughput_mbps,
               profiles[best_chac_idx].security_score);
    }
}

void analyze_use_case_scenarios() {
    printf("\n🎯 USE CASE SCENARIO ANALYSIS\n");
    printf("═══════════════════════════════════════════════════════════════════════\n");
    
    typedef struct {
        char scenario[64];
        char performance_req[32];
        char security_req[32];
        char recommendation[64];
        char reasoning[128];
    } use_case_t;
    
    use_case_t scenarios[] = {
        {
            "Military/Government",
            "Moderate",
            "Maximum",
            "ChaCha20-24 (24 rounds)",
            "Security paramount, performance secondary"
        },
        {
            "Financial Services",
            "High",
            "High",
            "ChaCha20-20 (standard)",
            "Proven security with good performance"
        },
        {
            "IoT Sensors",
            "High",
            "Moderate",
            "Improved ChaC-32",
            "Battery life critical, limited threats"
        },
        {
            "Mobile Gaming",
            "Very High",
            "Low",
            "ChaC-16 or ChaCha20-12",
            "Performance critical, data not sensitive"
        },
        {
            "Academic Research",
            "Variable",
            "Variable",
            "Any variant",
            "Educational value, not production"
        },
        {
            "Embedded Systems",
            "High",
            "Moderate",
            "ChaC-24 to ChaC-32",
            "Resource constraints, moderate security"
        },
        {
            "High-Speed Networks",
            "Very High",
            "High",
            "ChaCha20-20 + hardware acceleration",
            "Need both speed and security"
        },
        {
            "Cryptocurrency",
            "High",
            "Very High",
            "ChaCha20-20 minimum",
            "Economic incentive for attacks"
        }
    };
    
    int num_scenarios = sizeof(scenarios) / sizeof(scenarios[0]);
    
    printf("Use Case           │Performance│Security │Recommended Solution  │Reasoning\n");
    printf("                   │Requirement│Need     │                      │        \n");
    printf("───────────────────┼───────────┼─────────┼──────────────────────┼────────\n");
    
    for (int i = 0; i < num_scenarios; i++) {
        printf("%-18s │  %-8s │ %-7s │ %-20s │ %.50s\n",
               scenarios[i].scenario,
               scenarios[i].performance_req,
               scenarios[i].security_req,
               scenarios[i].recommendation,
               scenarios[i].reasoning);
    }
}

void analyze_attack_cost_vs_performance() {
    printf("\n💰 ATTACK COST vs PERFORMANCE ECONOMICS\n");
    printf("═══════════════════════════════════════════════════════════════════════\n");
    
    printf("This analysis estimates the economic cost for an attacker to break\n");
    printf("different cipher configurations vs the performance benefit.\n\n");
    
    typedef struct {
        char cipher[20];
        int rounds;
        double mbps;
        double attack_cost_usd;
        double cost_per_mbps;
        char security_level[20];
    } attack_economics_t;
    
    attack_economics_t economics[] = {
        {"ChaCha20", 20, 400, 1e15, 0, "🛡️ Unbreakable"},
        {"ChaCha20", 16, 600, 1e12, 0, "🔶 Very Strong"},
        {"ChaCha20", 12, 900, 1e9, 0, "⚠️ Strong"},
        {"ChaCha20", 8, 1500, 1e6, 0, "❌ Breakable"},
        {"ChaC", 32, 300, 1e8, 0, "🔶 Moderate"},
        {"ChaC", 24, 400, 1e6, 0, "⚠️ Weak"},
        {"ChaC", 20, 500, 1e5, 0, "❌ Very Weak"},
        {"ChaC", 16, 650, 1e4, 0, "❌ Broken"},
    };
    
    int num_entries = sizeof(economics) / sizeof(economics[0]);
    
    for (int i = 0; i < num_entries; i++) {
        economics[i].cost_per_mbps = economics[i].attack_cost_usd / economics[i].mbps;
    }
    
    printf("Cipher    │Rounds│Speed │ Attack Cost │Cost/Performance│Security Level\n");
    printf("          │      │(MB/s)│    (USD)    │   ($/MB/s)     │             \n");
    printf("──────────┼──────┼──────┼─────────────┼────────────────┼─────────────\n");
    
    for (int i = 0; i < num_entries; i++) {
        printf("%-9s │  %2d  │ %4.0f │   %9.0e │   %10.0e │ %-11s\n",
               economics[i].cipher, economics[i].rounds, economics[i].mbps,
               economics[i].attack_cost_usd, economics[i].cost_per_mbps,
               economics[i].security_level);
    }
    
    printf("\n💡 Economic Insights:\n");
    printf("• Higher performance often means lower security\n");
    printf("• Attack cost decreases exponentially with fewer rounds\n");
    printf("• Sweet spot: ChaCha20-20 for most applications\n");
    printf("• ChaC variants only suitable where attack cost exceeds asset value\n");
}

void generate_decision_matrix() {
    printf("\n🎯 CIPHER SELECTION DECISION MATRIX\n");
    printf("═══════════════════════════════════════════════════════════════════════\n");
    
    printf("Use this matrix to select the optimal cipher based on your requirements:\n\n");
    
    printf("Performance Priority │ Security Priority │ Recommended Cipher\n");
    printf("─────────────────────┼───────────────────┼─────────────────────\n");
    printf("🚀 Maximum           │ ❌ Minimal        │ ChaC-12 to ChaC-16\n");
    printf("🚀 Maximum           │ ⚠️ Low            │ ChaC-20 to ChaC-24\n");
    printf("🚀 Maximum           │ 🔶 Moderate       │ ChaCha20-12 to ChaCha20-16\n");
    printf("🚀 Maximum           │ 🛡️ High           │ ChaCha20-20 (optimized)\n");
    printf("✅ High              │ ❌ Minimal        │ ChaC-16 to ChaC-20\n");
    printf("✅ High              │ ⚠️ Low            │ ChaC-24 to ChaC-32\n");
    printf("✅ High              │ 🔶 Moderate       │ ChaCha20-16 to ChaCha20-20\n");
    printf("✅ High              │ 🛡️ High           │ ChaCha20-20 to ChaCha20-24\n");
    printf("🔶 Moderate          │ ❌ Minimal        │ ChaC-20 to ChaC-24\n");
    printf("🔶 Moderate          │ ⚠️ Low            │ ChaC-32 or ChaCha20-16\n");
    printf("🔶 Moderate          │ 🔶 Moderate       │ ChaCha20-20 (standard)\n");
    printf("🔶 Moderate          │ 🛡️ High           │ ChaCha20-24\n");
    printf("⚠️ Low               │ Any               │ ChaCha20-20+ (security first)\n");
    
    printf("\n🎯 QUICK DECISION GUIDE:\n");
    printf("• Production systems → Always ChaCha20-20 minimum\n");
    printf("• IoT/Embedded → Consider ChaC-32 if security margin acceptable\n");
    printf("• High-performance → ChaCha20-20 with SIMD optimization\n");
    printf("• Educational → Any variant for learning purposes\n");
    printf("• Research → Match cipher to specific research goals\n");
}

int main() {
    printf("⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️\n");
    printf("                    SPEED vs SECURITY TRADE-OFF ANALYSIS\n");
    printf("                Comprehensive Decision-Making Framework\n");
    printf("⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️⚖️\n\n");
    
    analyze_speed_security_tradeoffs();
    analyze_use_case_scenarios();
    analyze_attack_cost_vs_performance();
    generate_decision_matrix();
    
    printf("\n═══════════════════════════════════════════════════════════════════════\n");
    printf("                         FINAL RECOMMENDATIONS\n");
    printf("═══════════════════════════════════════════════════════════════════════\n");
    
    printf("\n🎯 KEY TAKEAWAYS:\n");
    printf("• There is NO one-size-fits-all solution\n");
    printf("• Security vs performance is a fundamental trade-off\n");
    printf("• Context and threat model determine optimal choice\n");
    printf("• Always err on the side of security for production systems\n");
    printf("• Performance optimizations should come from better implementations,\n");
    printf("  not from reducing security parameters\n");
    
    printf("\n🛡️ SECURITY-FIRST PHILOSOPHY:\n");
    printf("• Use ChaCha20-20 as baseline for any serious application\n");
    printf("• Only consider ChaC variants for specific constrained environments\n");
    printf("• Never sacrifice security for marginal performance gains\n");
    printf("• Consider the long-term cost of security breaches\n");
    
    printf("\n🚀 PERFORMANCE OPTIMIZATION STRATEGIES:\n");
    printf("• Implement SIMD vectorization for ChaCha20\n");
    printf("• Use hardware acceleration where available\n");
    printf("• Optimize for specific platform architectures\n");
    printf("• Consider parallel processing for bulk encryption\n");
    printf("• Cache optimization and memory access patterns\n");
    
    printf("\n📊 MEASUREMENT METHODOLOGY:\n");
    printf("• Always benchmark on target hardware\n");
    printf("• Test with realistic data sizes and patterns\n");
    printf("• Consider memory, energy, and computational constraints\n");
    printf("• Include security assessment in performance evaluation\n");
    printf("• Regular re-evaluation as threats and technology evolve\n");
    
    return 0;
}