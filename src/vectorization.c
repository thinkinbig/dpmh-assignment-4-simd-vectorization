#include "vectorization.h"
#include "prng.h"
#include <stdio.h>
#include <math.h>
#include <stdint.h>
#include <immintrin.h>
#include <sys/mman.h>
#include <string.h>
#include <malloc.h>


// Takes an array of chars and converts (scalar) all uppercase chars to lowercase ones
char *toLowerScalar(char *carray, uint32_t size) {
    for (uint32_t i = 0; i < size; i++) {
        uint8_t c = carray[i];
        uint8_t is_upper = ~(((c - 'A') | (25 - (c - 'A'))) >> 7) & 1;
        carray[i] = c + (is_upper * 32);
    }
    return carray;
}

// Checks if the CPU supports AVX2 instructions
int check_avx2_support() {
    return __builtin_cpu_supports("avx2");
}

// Checks if the CPU supports AVX512F instructions
int check_avx512f_support() {
    return __builtin_cpu_supports("avx512f") && __builtin_cpu_supports("avx512bw");
}


// char *toLowerScalar(char *carray, uint32_t size) {
//     for (uint32_t i = 0; i < size; i++) {
//         if (carray[i] >= 'A' && carray[i] <= 'Z') {
//             carray[i] += 32;
//         }
//     }
//     return carray;
// }

// char *toLowerScalar(char *carray, uint32_t size) {
//     uint32_t i = 0;
//     for (; i <= size-4; i+=4) {
//         uint8_t c0 = carray[i];
//         uint8_t c1 = carray[i+1];
//         uint8_t c2 = carray[i+2];
//         uint8_t c3 = carray[i+3];
//         uint8_t is_upper0 = ~(((c0 - 'A') | (25 - (c0 - 'A'))) >> 7) & 1;
//         uint8_t is_upper1 = ~(((c1 - 'A') | (25 - (c1 - 'A'))) >> 7) & 1;
//         uint8_t is_upper2 = ~(((c2 - 'A') | (25 - (c2 - 'A'))) >> 7) & 1;
//         uint8_t is_upper3 = ~(((c3 - 'A') | (25 - (c3 - 'A'))) >> 7) & 1;
//         carray[i] = c0 + (is_upper0 * 32);
//         carray[i+1] = c1 + (is_upper1 * 32);
//         carray[i+2] = c2 + (is_upper2 * 32);
//         carray[i+3] = c3 + (is_upper3 * 32);
//     }
//     for (; i < size; i++) {
//         uint8_t c = carray[i];
//         uint8_t is_upper = ~(((c - 'A') | (25 - (c - 'A'))) >> 7) & 1;
//         carray[i] = c + (is_upper * 32);
//     }
//     return carray;
// }





//Takes an array of chars and converts (vector) all uppercase chars to lowercase ones
// char *toLowerVector256(char *carray, uint32_t size){
//     // Step 1: align the array to 32 bytes (AVX2 alignment)
//     if (!check_avx2_support()) {
//         return toLowerScalar(carray, size);
//     }
//     uint32_t aligned_size = (size + 31) & ~31;
//     // uint8_t *aligned_carray = mmap(NULL, aligned_size, PROT_READ | PROT_WRITE, 
//     //                              MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
//     uint8_t *aligned_carray = (uint8_t *)memalign(32, aligned_size);
//     memcpy(aligned_carray, carray, size);
//     memset(aligned_carray + size, 0, aligned_size - size);

//     // Step 2: convert the array to lowercase using AVX2 instructions
//     for (uint32_t i = 0; i < aligned_size; i += 32) {
//         __m256i chars = _mm256_load_si256((__m256i *)&aligned_carray[i]);
//         // Check if the character is in the range 'A'-'Z'
//         __m256i sub_a = _mm256_sub_epi8(chars, _mm256_set1_epi8('A'));
//         __m256i sub_z = _mm256_sub_epi8(_mm256_set1_epi8('Z'), chars);
//         __m256i is_upper = _mm256_and_si256(
//             _mm256_cmpgt_epi8(sub_z, _mm256_set1_epi8(-1)),  // Check if <= 'Z'
//             _mm256_cmpgt_epi8(sub_a, _mm256_set1_epi8(-1))   // Check if >= 'A'
//         );
//         // If the character is uppercase, add 32
//         __m256i mask = _mm256_and_si256(is_upper, _mm256_set1_epi8(32));
//         chars = _mm256_add_epi8(chars, mask);
//         _mm256_store_si256((__m256i *)&aligned_carray[i], chars);
//     }

//     memcpy(carray, aligned_carray, size);
//     // munmap(aligned_carray, aligned_size);
//     free(aligned_carray);
//     return carray;
// }

char *toLowerVector256(char *carray, uint32_t size){
    uint32_t aligned_size = (size + 31) & ~31;
    uint8_t *aligned_carray = (uint8_t *)memalign(32, aligned_size);
    memcpy(aligned_carray, carray, size);
    memset(aligned_carray + size, 0, aligned_size - size);

    for (uint32_t i = 0; i < aligned_size; i += 32) {
        char_v256_t chars;
        memcpy(&chars.c[0], &aligned_carray[i], 32);

        char_v256_t sub_a, sub_z, is_upper, mask;
        for (uint32_t j = 0; j < 32; j++) {
            sub_a.c[j] = chars.c[j] - 'A';
        }

        for (uint32_t j = 0; j < 32; j++) {
            sub_z.c[j] = 'Z' - chars.c[j];
        }

        for (uint32_t j = 0; j < 32; j++) {
            is_upper.c[j] = (sub_z.c[j] >= 0) & (sub_a.c[j] >= 0);
        }

        for (uint32_t j = 0; j < 32; j++) {
            mask.c[j] = is_upper.c[j] ? 32 : 0;
        }

        for (uint32_t j = 0; j < 32; j++) {
            chars.c[j] += mask.c[j];
        }

        memcpy(&aligned_carray[i], &chars.c[0], 32);
    }

    memcpy(carray, aligned_carray, size);
    free(aligned_carray);
    return carray;
}

// Takes an array of chars and converts (vector) all uppercase chars to lowercase ones
// char *toLowerVector512(char *carray, uint32_t size){
//     if (!check_avx2_support()) {
//         return toLowerScalar(carray, size);
//     }
//     uint64_t aligned_size = (size + 63) & ~63;
//     uint8_t *aligned_carray = (uint8_t *)memalign(64, aligned_size);
//     memcpy(aligned_carray, carray, size);
//     memset(aligned_carray + size, 0, aligned_size - size);

//     for (uint64_t i = 0; i < aligned_size; i += 64) {
//         __m512i chars = _mm512_load_si512((__m512i *)&aligned_carray[i]);

//         __m512i sub_a = _mm512_sub_epi8(chars, _mm512_set1_epi8('A'));
//         __m512i sub_z = _mm512_sub_epi8(_mm512_set1_epi8('Z'), chars);
//         __mmask64 mask_z = _mm512_cmpgt_epi8_mask(sub_z, _mm512_set1_epi8(-1));  // Check if <= 'Z'
//         __mmask64 mask_a = _mm512_cmpgt_epi8_mask(sub_a, _mm512_set1_epi8(-1));  // Check if >= 'A'
//         __mmask64 is_upper_mask = mask_z & mask_a;
//         __m512i is_upper = _mm512_movm_epi8(is_upper_mask);
//         // If the character is uppercase, add 32
//         __m512i mask = _mm512_and_si512(is_upper, _mm512_set1_epi8(32));
//         chars = _mm512_add_epi8(chars, mask);
//         _mm512_store_si512((__m512i *)&aligned_carray[i], chars);
//     }

//     memcpy(carray, aligned_carray, size);
//     free(aligned_carray);
//     return carray;
// }

char *toLowerVector512(char *carray, uint32_t size){
    uint64_t aligned_size = (size + 63) & ~63;
    uint8_t *aligned_carray = (uint8_t *)memalign(64, aligned_size);
    memcpy(aligned_carray, carray, size);
    memset(aligned_carray + size, 0, aligned_size - size);

    for (uint64_t i = 0; i < aligned_size; i += 64) {
        char_v512_t chars;
        memcpy(&chars.c[0], &aligned_carray[i], 64);

        char_v512_t sub_a, sub_z, is_upper, mask;

        for (uint32_t j = 0; j < 64; j++) {
            sub_a.c[j] = chars.c[j] - 'A';
        }

        for (uint32_t j = 0; j < 64; j++) {
            sub_z.c[j] = 'Z' - chars.c[j];
        }

        for (uint32_t j = 0; j < 64; j++) {
            is_upper.c[j] = (sub_z.c[j] >= 0) & (sub_a.c[j] >= 0);
        }

        for (uint32_t j = 0; j < 64; j++) {
            mask.c[j] = is_upper.c[j] ? 32 : 0;
        }

        for (uint32_t j = 0; j < 64; j++) {
            chars.c[j] += mask.c[j];
        }

        memcpy(&aligned_carray[i], &chars.c[0], 64);
        
    }

    memcpy(carray, aligned_carray, size);
    free(aligned_carray);
    return carray;
}

char *toLowerVector(char *carray, uint32_t size){
    // Check if avx512f is supported
    if (!check_avx512f_support()) {
        return toLowerVector256(carray, size);
    }
    return toLowerVector512(carray, size);
}


// char *toLowerVector(char *carray, uint32_t size){
//     // Step 1: align the array to 16 bytes (SSE alignment)
//     uint32_t aligned_size = (size + 15) & ~15;
//     uint8_t *aligned_carray = (uint8_t *)memalign(16, aligned_size);
//     memcpy(aligned_carray, carray, size);
//     memset(aligned_carray + size, 0, aligned_size - size);

//     // Step 2: convert the array to lowercase using SSE4.2 instructions
//     for (uint32_t i = 0; i < aligned_size; i += 16) {
//         __m128i chars = _mm_load_si128((__m128i *)&aligned_carray[i]);
//         // Check if the character is in the range 'A'-'Z'
//         __m128i sub_a = _mm_sub_epi8(chars, _mm_set1_epi8('A'));
//         __m128i sub_z = _mm_sub_epi8(_mm_set1_epi8('Z'), chars);
//         __m128i is_upper = _mm_and_si128(
//             _mm_cmpgt_epi8(sub_z, _mm_set1_epi8(-1)),  // Check if <= 'Z'
//             _mm_cmpgt_epi8(sub_a, _mm_set1_epi8(-1))   // Check if >= 'A'
//         );
//         // If the character is uppercase, add 32
//         __m128i mask = _mm_and_si128(is_upper, _mm_set1_epi8(32));
//         chars = _mm_add_epi8(chars, mask);
//         _mm_store_si128((__m128i *)&aligned_carray[i], chars);
//     }
//     memcpy(carray, aligned_carray, size);
//     free(aligned_carray);
//     return carray;
// }


// // Fallback to pass the CI pipeline
// char *toLowerVector(char *carray, uint32_t size){
//     return toLowerScalar(carray, size);
// }

// Computes 
// Computes Mandelbrot fractal 
void mandelbrotScalar(float xmin, float xmax, float ymin, float ymax, uint32_t maxiter, uint32_t width, uint32_t height, uint8_t *pixelarray) {
    double start=getCurTime();
    // Calculate size of pixel
    float dx=(xmax-xmin)/width;
    float dy=(ymax-ymin)/height;
    // Position in complex plane  
    float xp,yp;
    // Position of current point
    float u, v;
    // Position in pixel array
    uint32_t pos=0;
    for(int i=0; i<height; i++) {
        yp=ymax-(i*dy);
        for(int j=0; j<width; j++) {
            // Reset point data  
            float u=0.0;
            float v=0.0;
            float u2=0.0;
            float v2=0.0;
            xp=xmin+(j*dx);
            // Number of iterations
            uint32_t k;
            // Start iterations
                for(k=1; (k<maxiter)&&((u2+v2)<4.0); k++) {
                        v=(2*u*v)+yp;
                        u=u2-v2+xp;
                        u2=u*u;
                        v2=v*v;
                };
            // Set the colors of the pixels
            if(k>=maxiter) {
                // Black pixel
                pixelarray[pos]=0x0;
                pixelarray[pos+1]=0x0;
                pixelarray[pos+2]=0x0;
            }
            else {
                // Color pixel
                pixelarray[pos]=(uint8_t)(k&255);
                pixelarray[pos+1]=(uint8_t)((k>>8)&255);
                pixelarray[pos+2]=(uint8_t)((k>>16)&255);
            };
            pos+=3;
        }
  }
  double end=getCurTime();
  double time=end-start;
  printf("Mandelbrot took: %.8lfs\nPixel Time: %.8lfs\n",time, time/((double)(height*width)));
}

void mandelbrotVector(float xmin, float xmax, float ymin, float ymax,
                      uint32_t maxiter, uint32_t width, uint32_t height,
                      uint8_t *pixelarray) {

    double start = getCurTime();

    float dx = (xmax - xmin) / width;
    float dy = (ymax - ymin) / height;

    for (uint32_t i = 0; i < height; ++i) {
        float yp = ymax - i * dy;

        for (uint32_t j = 0; j < width; j += 8) {
            __m256 xp_vec = _mm256_setr_ps(
                xmin + j*dx, xmin + (j+1)*dx, xmin + (j+2)*dx, xmin + (j+3)*dx,
                xmin + (j+4)*dx, xmin + (j+5)*dx, xmin + (j+6)*dx, xmin + (j+7)*dx);

            __m256 u_vec = _mm256_setzero_ps();
            __m256 v_vec = _mm256_setzero_ps();
            __m256 u2_vec = _mm256_setzero_ps();
            __m256 v2_vec = _mm256_setzero_ps();

            __m256 two = _mm256_set1_ps(2.0f);
            __m256 four = _mm256_set1_ps(4.0f);

            __m256i iter_counter = _mm256_setzero_si256();
            __m256i active_mask = _mm256_set1_epi32(0xFFFFFFFF);

            for (uint32_t k = 0; k < maxiter; ++k) {
                // v = 2uv + yp
                __m256 uv2 = _mm256_mul_ps(_mm256_mul_ps(u_vec, v_vec), two);
                v_vec = _mm256_add_ps(uv2, _mm256_set1_ps(yp));

                // u = u² - v² + xp
                u_vec = _mm256_add_ps(_mm256_sub_ps(u2_vec, v2_vec), xp_vec);

                // u² = u * u
                u2_vec = _mm256_mul_ps(u_vec, u_vec);
                // v² = v * v
                v2_vec = _mm256_mul_ps(v_vec, v_vec);

                // divergence check: u² + v² < 4
                __m256 diverged = _mm256_cmp_ps(_mm256_add_ps(u2_vec, v2_vec), four, _CMP_LT_OQ);
                
                // increment iteration count only for non-diverged pixels
                __m256i mask = _mm256_castps_si256(diverged);
                iter_counter = _mm256_add_epi32(iter_counter, _mm256_and_si256(mask, _mm256_set1_epi32(1)));

                // update active mask
                active_mask = _mm256_and_si256(active_mask, mask);

                // exit early if all pixels have diverged
                if (_mm256_testz_si256(active_mask, active_mask)) break;
            }

            int32_t iters[8];
            _mm256_storeu_si256((__m256i*)iters, iter_counter);

            for (int p = 0; p < 8 && j + p < width; ++p) {
                uint32_t k = iters[p];
                uint32_t pos = (i * width + j + p) * 3;

                if (k >= maxiter) {
                    pixelarray[pos] = 0x0;
                    pixelarray[pos + 1] = 0x0;
                    pixelarray[pos + 2] = 0x0;
                } else {
                    pixelarray[pos] = (uint8_t)(k & 255);
                    pixelarray[pos + 1] = (uint8_t)((k >> 8) & 255);
                    pixelarray[pos + 2] = (uint8_t)((k >> 16) & 255);
                }
            }
        }
    }

    double end = getCurTime();
    double time = end - start;
    printf("Mandelbrot took: %.8lfs\nPixel Time: %.8lfs\n", time, time / ((double)(height * width)));
}
