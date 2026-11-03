#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <SDL2/SDL.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 128

#define FPS 30
#define MILLISECS_PER_FRAME (1000 / FPS)

static SDL_Window* window = NULL;
static SDL_Renderer* renderer = NULL;

static uint32_t* framebuffer = NULL;

static SDL_Texture* framebuffer_texture = NULL;

static uint16_t window_width = 800;
static uint16_t window_height = 800;

bool create_window(void) {
	if (SDL_Init(SDL_INIT_EVERYTHING) != 0) {
		fprintf(stderr, "Error initializing SDL.\n");
		return false;
	}

	window = SDL_CreateWindow("Triangle rasterization", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, window_width, window_height, 0);
	if (!window) {
		fprintf(stderr, "Error creating SDL window.\n");
		return false;
	}

	renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC);
	if (!renderer) {
		fprintf(stderr, "Error creating SDL renderer.\n");
		return false;
	}

	framebuffer = malloc(sizeof(uint32_t) * SCREEN_WIDTH * SCREEN_HEIGHT);
	if (!framebuffer) {
		fprintf(stderr, "Error allocating memory for the framebuffer.\n");
		return false;
	}

	framebuffer_texture = SDL_CreateTexture(
		renderer,
		SDL_PIXELFORMAT_RGBA32,
		SDL_TEXTUREACCESS_STREAMING,
		SCREEN_WIDTH,
		SCREEN_HEIGHT
	);

	return true;
}

void draw_pixel(uint8_t x, uint8_t y, uint32_t color) {
	if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) {
		return;
	}
	framebuffer[(SCREEN_WIDTH * y) + x] = color;
}

void render_framebuffer(void) {
	SDL_UpdateTexture(
		framebuffer_texture,
		NULL,
		framebuffer,
		(int)(SCREEN_WIDTH * sizeof(uint32_t))
	);
	SDL_RenderCopy(renderer, framebuffer_texture, NULL, NULL);
	SDL_RenderPresent(renderer);
}

void clear_framebuffer(uint32_t color) {
	for (uint16_t i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
		framebuffer[i] = color;
	}
}

void fix_framerate(void) {
	static int32_t previous_frame_time = 0;
	int time_ellapsed = SDL_GetTicks() - previous_frame_time;
	int time_to_wait = MILLISECS_PER_FRAME - time_ellapsed;
	if (time_to_wait > 0 && time_to_wait < MILLISECS_PER_FRAME) {
		SDL_Delay(time_to_wait);
	}
	previous_frame_time = SDL_GetTicks();
}

void destroy_window(void) {
	free(framebuffer);
	SDL_DestroyTexture(framebuffer_texture);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
}

typedef struct {
	float x;
	float y;
} vec2_t;

vec2_t vec2_new(float x, float y) {
	vec2_t result = { x, y };
	return result;
}

vec2_t vec2_add(vec2_t* a, vec2_t* b) {
	vec2_t result = {
	  .x = a->x + b->x,
	  .y = a->y + b->y
	};
	return result;
}

vec2_t vec2_sub(vec2_t* a, vec2_t* b) {
	vec2_t result = {
	  .x = a->x - b->x,
	  .y = a->y - b->y
	};
	return result;
}

vec2_t vec2_mul(vec2_t* v, float factor) {
	vec2_t result = {
	  .x = v->x * factor,
	  .y = v->y * factor
	};
	return result;
}

vec2_t vec2_div(vec2_t* v, float factor) {
	vec2_t result = {
	  .x = v->x / factor,
	  .y = v->y / factor
	};
	return result;
}

float vec2_length(vec2_t* v) {
	return sqrt(v->x * v->x + v->y * v->y);
}

float vec2_dot(vec2_t* a, vec2_t* b) {
	return (a->x * b->x) + (a->y * b->y);
}

float vec2_cross(vec2_t* a, vec2_t* b) {
	return a->x * b->y - a->y * b->x;
}

void vec2_normalize(vec2_t* v) {
	float length = vec2_length(v);
	v->x /= length;
	v->y /= length;
}

vec2_t vec2_rotate(vec2_t v, vec2_t center, float angle) {
	vec2_t rot;
	v.x -= center.x;
	v.y -= center.y;
	rot.x = v.x * cos(angle) - v.y * sin(angle);
	rot.y = v.x * sin(angle) + v.y * cos(angle);
	rot.x += center.x;
	rot.y += center.y;
	return rot;
}

#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))

bool is_running = false;

vec2_t vertices[4] = {
  {.x = 40, .y = 40 },
  {.x = 80, .y = 40 },
  {.x = 40, .y = 80 },
  {.x = 90, .y = 90 },
};

typedef struct {
	uint8_t r;
	uint8_t g;
	uint8_t b;
} color_t;

color_t colors[3] = {
  {.r = 0xFF, .g = 0x00, .b = 0x00 },
  {.r = 0x00, .g = 0xFF, .b = 0x00 },
  {.r = 0x00, .g = 0x00, .b = 0xFF }
};

void process_input(void) {
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		switch (event.type) {
		case SDL_QUIT:
			is_running = false;
			break;
		case SDL_KEYDOWN:
			if (event.key.keysym.sym == SDLK_ESCAPE)
				is_running = false;
			break;
		}
	}
}

bool is_top_left(vec2_t* start, vec2_t* end) {
	vec2_t edge = { end->x - start->x, end->y - start->y };
	bool is_top_edge = edge.y == 0 && edge.x > 0;
	bool is_left_edge = edge.y < 0;
	return is_top_edge || is_left_edge;
}

float edge_cross(vec2_t* a, vec2_t* b, vec2_t* p) {
	vec2_t ab = { b->x - a->x, b->y - a->y };
	vec2_t ap = { p->x - a->x, p->y - a->y };
	return ab.x * ap.y - ab.y * ap.x;
}

void triangle_fill(vec2_t v0, vec2_t v1, vec2_t v2) {
	// Finds the bounding box with all candidate pixels
	int x_min = floor(MIN(MIN(v0.x, v1.x), v2.x));
	int y_min = floor(MIN(MIN(v0.y, v1.y), v2.y));
	int x_max = ceil(MAX(MAX(v0.x, v1.x), v2.x));
	int y_max = ceil(MAX(MAX(v0.y, v1.y), v2.y));

	// Compute the constant delta_s that will be used for the horizontal and vertical steps
	float delta_w0_col = (v1.y - v2.y);
	float delta_w1_col = (v2.y - v0.y);
	float delta_w2_col = (v0.y - v1.y);
	float delta_w0_row = (v2.x - v1.x);
	float delta_w1_row = (v0.x - v2.x);
	float delta_w2_row = (v1.x - v0.x);

	// Compute the area of the entire triangle/parallelogram
	float area = edge_cross(&v0, &v1, &v2);

	// Fill convention (top-left rasterization rule)
	float bias0 = is_top_left(&v1, &v2) ? 0 : -0.0001;
	float bias1 = is_top_left(&v2, &v0) ? 0 : -0.0001;
	float bias2 = is_top_left(&v0, &v1) ? 0 : -0.0001;

	vec2_t p0 = { x_min + 0.5f, y_min + 0.5f };
	float w0_row = edge_cross(&v1, &v2, &p0) + bias0;
	float w1_row = edge_cross(&v2, &v0, &p0) + bias1;
	float w2_row = edge_cross(&v0, &v1, &p0) + bias2;

	// Loop all candidate pixels inside the bounding box
	for (int y = y_min; y <= y_max; y++) {
		float w0 = w0_row;
		float w1 = w1_row;
		float w2 = w2_row;
		for (int x = x_min; x <= x_max; x++) {
			bool is_inside = w0 >= 0 && w1 >= 0 && w2 >= 0;
			if (is_inside) {
				float alpha = w0 / area;
				float beta = w1 / area;
				float gamma = w2 / area;

				int a = 0xFF;
				int r = (alpha)*colors[0].r + (beta)*colors[1].r + (gamma)*colors[2].r;
				int g = (alpha)*colors[0].g + (beta)*colors[1].g + (gamma)*colors[2].g;
				int b = (alpha)*colors[0].b + (beta)*colors[1].b + (gamma)*colors[2].b;

				uint32_t interp_color = 0x00000000;
				interp_color = (interp_color | a) << 8;
				interp_color = (interp_color | b) << 8;
				interp_color = (interp_color | g) << 8;
				interp_color = (interp_color | r);

				draw_pixel(x, y, interp_color);
			}
			w0 += delta_w0_col;
			w1 += delta_w1_col;
			w2 += delta_w2_col;
		}
		w0_row += delta_w0_row;
		w1_row += delta_w1_row;
		w2_row += delta_w2_row;
	}
}

void render(void) {
	clear_framebuffer(0xFF000000);

	float angle = (SDL_GetTicks() / 1000.0f) * 0.1;

	vec2_t center = { SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT / 2.0f };

	vec2_t v0 = vec2_rotate(vertices[0], center, angle);
	vec2_t v1 = vec2_rotate(vertices[1], center, angle);
	vec2_t v2 = vec2_rotate(vertices[2], center, angle);
	vec2_t v3 = vec2_rotate(vertices[3], center, angle);

	triangle_fill(v0, v1, v2);
	triangle_fill(v3, v2, v1);

	render_framebuffer();
}

int main(void) {
	is_running = create_window();

	while (is_running) {
		fix_framerate();
		process_input();
		render();
	}

	destroy_window();

	return EXIT_SUCCESS;
}
