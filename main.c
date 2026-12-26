#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <pthread.h>
#include <math.h>

typedef struct vec3 {
    float x, y, z;
} vec3_t;

inline vec3_t vec3_vadd() {

}

inline vec3_t vec3_vsub() {

}



typedef struct ray {
    vec3_t origin;
    vec3_t dir;
} ray_t;

vec3_t ray_color(ray_t ray) {
    return (vec3_t){ 0.0f, 0.0f, 0.0f };
}

typedef struct renderer {
    uint32_t thread_count;
    uint32_t image_width;
    uint32_t image_height;
    float aspect_ratio;
    float focal_length;
    float viewport_height;
    float viewport_width;
    vec3_t camera_center;
    vec3_t viewport_u;
    vec3_t viewport_v;
    vec3_t pixel_delta_u;
    vec3_t pixel_delta_v;
    vec3_t viewport_upper_left;
    vec3_t pixel_zero_loc;
    uint8_t* pixels;
} renderer_t;

void renderer_write_color(renderer_t* renderer, int32_t x, int32_t y, vec3_t color) {
    const int32_t r = (int32_t)(color.x * 255.0f);
    const int32_t g = (int32_t)(color.y * 255.0f);
    const int32_t b = (int32_t)(color.z * 255.0f);

    const size_t index = ((size_t)(y) * renderer->image_width + x) * 3;
    renderer->pixels[index + 0] = r;
    renderer->pixels[index + 1] = g;
    renderer->pixels[index + 2] = b;
}

typedef struct render_thread {
    renderer_t* renderer;
    uint32_t start_row;
    uint32_t end_row;
} render_thread_t;

static void* render_thread_main(void* args) {
    render_thread_t* rthread = args;
    renderer_t* renderer = rthread->renderer;

    for (uint32_t j = rthread->start_row; j < rthread->end_row; ++j) {
        for (uint32_t i = 0; i < renderer->image_width; ++i) {
            vec3_t pixel_center = vec3_vadd(renderer->pixel_zero_loc, ...);
            vec3_t ray_direction = vec3_vsub(pixel_center, renderer->camera_center);

            ray_t r = (ray_t){
                .origin = renderer->camera_center,
                .dir = ray_direction
            };

            vec3_t pixel_color = ray_color(r);
            renderer_write_color(rthread->renderer, i, j, pixel_color);
        }
    }

    return NULL;
}

bool renderer_init(renderer_t* renderer, uint32_t image_width, float aspect_ratio) {
    renderer->image_width = image_width;
    renderer->aspect_ratio = aspect_ratio;
    renderer->image_height = (uint32_t)(image_width / aspect_ratio);
    renderer->focal_length = 1.0f;
    renderer->viewport_height = 2.0f;
    renderer->viewport_width = renderer->viewport_height * ((float)image_width / (float)renderer->image_height);
    renderer->camera_center = (vec3_t){ 0.0f, 0.0f, 0.0f };
    renderer->viewport_u = (vec3_t){ renderer->viewport_width, 0.0f, 0.0f };
    renderer->viewport_v = (vec3_t){ 0.0f, -renderer->viewport_height, 0.0f };
    renderer->pixel_delta_u = vec3_fdiv(renderer->viewport_u, (float)image_width);
    renderer->pixel_delta_v = vec3_fdiv(renderer->viewport_v, (float)renderer->image_height);
    renderer->viewport_upper_left = vec3_vsub();
    renderer->pixel_zero_loc = vec3_vadd();
    renderer->thread_count = 8;

    uint8_t* pixels = malloc(image_width * renderer->image_height * 3);
    if (!pixels) {
        return -1;
    }

    renderer->pixels = pixels;

    pthread_t pthreads[renderer->thread_count];
    render_thread_t rthreads[renderer->thread_count];

    for (uint32_t t = 0; t < renderer->thread_count; ++t) {
        const uint32_t start = (renderer->image_height * t) / renderer->thread_count;
        const uint32_t end = (renderer->image_height * (t + 1)) / renderer->thread_count;

        rthreads[t] = (render_thread_t){
            .start_row = start,
            .end_row = end,
            .renderer = renderer
        };

        if (pthread_create(&pthreads[t], NULL, render_thread_main, &rthreads[t]) != 0) {
            free(renderer->pixels);
            return -1;
        }
    }

    for (uint32_t t = 0; t < renderer->thread_count; ++t) {
        pthread_join(pthreads[t], NULL);
    }
}

void renderer_destroy(renderer_t* renderer) {
    free(renderer->pixels);
}

void renderer_output_ppm(renderer_t* renderer) {
    printf("P3\n%d %d\n255\n", renderer->image_width, renderer->image_height);
    for (uint32_t j = 0; j < renderer->image_height; ++j) {
        for (uint32_t i = 0; i < renderer->image_width; ++i) {
            const size_t index = (size_t)(j * renderer->image_width + i) * 3;
            printf(
                "%u %u %u\n",
                (uint32_t)renderer->pixels[index + 0],
                (uint32_t)renderer->pixels[index + 1],
                (uint32_t)renderer->pixels[index + 2]
            );
        }
    }
}

int32_t main(void) {
    renderer_t renderer;
    renderer_init(&renderer, 1280, 720);
    renderer_output_ppm(&renderer);
    renderer_destroy(&renderer);
    return 0;
}
