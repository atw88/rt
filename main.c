#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <pthread.h>
#include <math.h>

const int32_t IMG_WIDTH = 1280;
const int32_t IMG_HEIGHT = 720;
const int32_t THREAD_COUNT = 8;

typedef struct vec3 {
    float x, y, z;
} vec3_t;

typedef struct ray {
    vec3_t origin;
    vec3_t dir;
} ray_t;

vec3_t ray_color(ray_t ray) {
    return (vec3_t){ 0.0f, 0.0f, 0.0f };
}

void write_color(uint8_t* pixels, int32_t x, int32_t y, vec3_t color) {
    const int32_t r = (int32_t)(color.x * 255.0f);
    const int32_t g = (int32_t)(color.y * 255.0f);
    const int32_t b = (int32_t)(color.z * 255.0f);

    const size_t index = ((size_t)(y) * IMG_WIDTH + x) * 3;

    pixels[index + 0] = r;
    pixels[index + 1] = g;
    pixels[index + 2] = b;
}

typedef struct render_thread {
    int32_t start_row;
    int32_t end_row;
    uint8_t* pixels;
} render_thread_t;

static void* render_thread_main(void* args) {
    render_thread_t* rthread = args;

    for (int32_t j = rthread->start_row; j < rthread->end_row; ++j) {
        for (int32_t i = 0; i < IMG_WIDTH; ++i) {
            vec3_t ray_direction = pixel_center - CAMERA_CENTER;

            ray_t r = (ray_t){
                .origin = CAMERA_CENTER,
                .dir = ray_direction
            };

            vec3_t pixel_color = ray_color(r);
            write_color(rthread->pixels, i, j, pixel_color);
        }
    }

    return NULL;
}

int32_t main(void) {
    uint8_t* pixels = malloc((size_t)IMG_WIDTH * IMG_HEIGHT * 3);
    if (!pixels) {
        return -1;
    }

    pthread_t pthreads[THREAD_COUNT];
    render_thread_t rthreads[THREAD_COUNT];

    for (int32_t t = 0; t < THREAD_COUNT; ++t) {
        const int32_t start = (IMG_HEIGHT * t) / THREAD_COUNT;
        const int32_t end = (IMG_HEIGHT * (t + 1)) / THREAD_COUNT;

        rthreads[t] = (render_thread_t){
            .start_row = start,
            .end_row = end,
            .pixels = pixels
        };

        if (pthread_create(&pthreads[t], NULL, render_thread_main, &rthreads[t]) != 0) {
            free(pixels);
            return -1;
        }
    }

    for (int32_t t = 0; t < THREAD_COUNT; ++t) {
        pthread_join(pthreads[t], NULL);
    }

    printf("P3\n%d %d\n255\n", IMG_WIDTH, IMG_HEIGHT);

    for (int32_t j = 0; j < IMG_HEIGHT; ++j) {
        for (int32_t i = 0; i < IMG_WIDTH; ++i) {
            const size_t index = ((size_t)j * IMG_WIDTH + i) * 3;
            printf(
                "%u %u %u\n",
                (uint32_t)pixels[index + 0],
                (uint32_t)pixels[index + 1],
                (uint32_t)pixels[index + 2]
            );
        }
    }

    free(pixels);
    return 0;
}
