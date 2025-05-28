#include "vectorization.h"
#include "prng.h"
#include <stdio.h>
#include <math.h>
#include <immintrin.h>

// Takes an array of chars and converts (scalar) all uppercase chars to lowercase ones
char *toLowerScalar(char *carray, uint32_t size){
    return carray;
}

// Takes an array of chars and converts (vector) all uppercase chars to lowercase ones
char *toLowerVector(char *carray, uint32_t size){
    return carray;
}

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
