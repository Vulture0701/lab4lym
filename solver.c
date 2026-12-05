#include "solver.h"
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define M_MAX     40      
#define N_E       9
#define N_POLICY  3
#define K_TRIALS  50    
#define M_TRIALS  400    

static const int E_set[N_E] = {1, 2, 3, 4, 5, 6, 8, 12, 16};

static double obsA[M_MAX + 1];   /* reload hits, single-set probe          */
static double obsB[M_MAX + 1];   /* [0,m,0] probe hits, single-set         */

static int simulate_round(int E, int pol, int x, int *time, int cache[], int valid[], int stamp[]){  //也可以在simulate中插入宏定义函数来实现，变量作用域比较友好
    int blk = x; //只是模拟的地址，没有地址码
    int hit = 0, pos = -1;

    for(int j = 0; j < E; j++){
        if(valid[j] && cache[j] == blk){
            hit = 1;
            pos = j;
            break;
        } 
    }

    if(hit){
        if(pol == 0) stamp[pos] = ++(*time);
        return 1;
    }
    else{
        int empty = -1;
        for(int j = 0; j < E; j++){
            if(!valid[j]){
                empty = j;
                break;
            }
        }
        if(empty != -1){
            valid[empty] = 1;
            cache[empty] = blk;
            stamp[empty] = ++(*time);
        }else{
            int victim = 0;
            if(pol == 2){
                victim = rand() % E;
            }else{
                for(int j = 1; j < E; j++){
                    if(stamp[j] < stamp[victim]){
                        victim = j;
                    }
                }
            }
            valid[victim] = 1;
            cache[victim] = blk;
            stamp[victim] = ++(*time);
        }
        return 0;
    }
}

/* Simulate warm(0..m-1); probe(0,m,0); reload(0..m-1) */
static void simulate(int E, int pol, int m, double *hR_out, double *hP_out)
{
    int trials = (pol == 2) ? M_TRIALS : 1;
    double sumR = 0.0, sumP = 0.0;
    for (int t = 0; t < trials; t++) {
        int cache[16];
        memset(cache, -1, sizeof(cache));
        int valid[16] = {0};
        int stamp[16] = {0};

        int hR = 0, hP = 0;
        int time = 0;
        for(int i = 0; i < m; i++){
            simulate_round(E, pol, i, &time, cache, valid, stamp);
        }

        hP += simulate_round(E, pol, 0, &time, cache, valid, stamp);
        hP += simulate_round(E, pol, m, &time, cache, valid, stamp);
        hP += simulate_round(E, pol, 0, &time, cache, valid, stamp);

        for(int i = 0; i < m; i++){
            hR += simulate_round(E, pol, i, &time, cache, valid, stamp);
        }

        sumP += hP; sumR += hR;
    }
    *hP_out = sumP / trials;
    *hR_out = sumR / trials;
}

void solve(void)
{
    srand(20240607u);
    uint32_t base = 0x10000000u;

    // b
    int b = 3;
    cache_flush();
    cache_load(0);                           
    while (b <= 7 && cache_load(1u << b)) b++;

    // E,policy
    uint32_t D9 = 1u << (9 + b);
    for (int m = 1; m <= M_MAX; m++) {
        int aA = 0, aB = 0;
        for (int k = 0; k < K_TRIALS; k++) {
            cache_flush();
            for (int i = 0; i < m; i++){
                cache_load(base + (uint32_t)i * D9); 
            }                                      // warm  

            aB += cache_load(base + 0u);           
            aB += cache_load(base + (uint32_t)m * D9); 
            aB += cache_load(base + 0u);           //0,m,0

            for (int i = 0; i < m; i++){           // reload 
                if (cache_load(base + (uint32_t)i * D9)) 
                    aA++;

            }
        }
        obsA[m] = (double)aA / K_TRIALS;          //注意不是整除
        obsB[m] = (double)aB / K_TRIALS;
    }

    double best_err = 1e300;
    int best_E = E_set[0], best_pol = 0;
    for (int ei = 0; ei < N_E; ei++)
        for (int pol = 0; pol < N_POLICY; pol++) {
            double err = 0.0;
            for (int m = 1; m <= M_MAX; m++) {
                double hR, hP;
                simulate(E_set[ei], pol, m, &hR, &hP);
                err += fabs(obsA[m] - hR) + fabs(obsB[m] - hP);
            }
            if (err < best_err - 1e-6){ 
                best_err = err;
                best_E = E_set[ei]; 
                best_pol = pol; 
            }
        }


    // s
    int best_s = 9;
    for (int k = 1; k <= 9; k++) {
        uint32_t Dk = 1u << (k + b);
        cache_flush();
        for (int i = 0; i <= best_E; i++){
            cache_load(base + (uint32_t)i * Dk); 
        } 

        int conflict = 0;
        for (int i = 0; i <= best_E; i++){
            if (!cache_load(base + (uint32_t)i * Dk)){
                conflict = 1;
                break;
            }
        }

        if (conflict) {
            best_s = k; 
            break; 
        }
    }

    // write allocate 
    int write_allocate = 1;
    cache_flush();
    cache_store(0);
    if (!cache_load(0)) write_allocate = 0;

    report(b, best_s, best_E, best_pol, write_allocate);
}
