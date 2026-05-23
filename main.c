#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <time.h>
#include <math.h>
#include <stdbool.h>
#include <string.h>

#define BALL_COUNT 7000
#define BALL_RADIUS_MIN 1
#define BALL_RADIUS_MAX 1
#define BALL_CHAR '#'

#define FPS 60

#define G 0.3
#define BOUNCE_DAMPING 0.7

#define C_RESET "\033[0m"

#define RAND_COLOR() (30 + rand() % 8)
#define RAND_RANGE(min, max) ((min) + rand() % ((max) - (min) + 1))

typedef struct {
	float x;
	float y;
} vector;

typedef struct {
	vector pos;
	vector vel;
	int rad;
	int color;
} ball;

typedef struct {
	char ch;
	int color;
} pixel;

pixel* screen = NULL;

ball balls[BALL_COUNT];
int X_BOUND, Y_BOUND;

void draw_circle(int x, int y, int rad, int color) {

	for (int cx = -rad; cx <= rad; cx++) {
		for (int cy = -rad; cy <= rad; cy++) {

			if (cx*cx + cy*cy <= rad*rad) {

				int posx = x + cx;
				int posy = y + cy;

				if (posx >= 0 && posx < X_BOUND &&
				    posy >= 0 && posy < Y_BOUND) {

					int idx = posy * X_BOUND + posx;

					screen[idx].ch = BALL_CHAR;
					screen[idx].color = color;
				}
			}
		}
	}
}

void draw_balls(ball *balls) {

	for (int i = 0; i < BALL_COUNT; i++) {
		draw_circle(
			(int)balls[i].pos.x,
			(int)balls[i].pos.y,
			balls[i].rad,
			balls[i].color
		);
	}
}

void draw_screen() {
	printf("\033[H");

	int last_color = -1;

	for (int y = 0; y < Y_BOUND; y++) {
		for (int x = 0; x < X_BOUND; x++) {

			pixel p = screen[y * X_BOUND + x];

			if (p.color != last_color) {

				if (p.color == 0)
					printf(C_RESET);
				else
					printf("\033[%dm", p.color);

				last_color = p.color;
			}

			putchar(p.ch);
		}
	}

	printf(C_RESET);
}

void clear_screen() {

	int size = X_BOUND * Y_BOUND;

	for (int i = 0; i < size; i++) {
		screen[i].ch = ' ';
		screen[i].color = 0;
	}
}

void resolve_collision(ball *b1, ball *b2) {
	vector dv;
	dv.x = b2->pos.x - b1->pos.x;
	dv.y = b2->pos.y - b1->pos.y;
	float dist = dv.x*dv.x + dv.y*dv.y;

	int r1 = b1->rad;
	int r2 = b2->rad;

	if(dist > (r1 + r2)*(r1 + r2)) return; // No collision

	dist = sqrt(dist);
	// We square the distance now only when we know there is a collision
	if(dist < 0.0001f) return;
	
	// First we seperate the balls
	vector nv;
	nv.x = dv.x / dist;
	nv.y = dv.y / dist;
	
	float overlap = (r1 + r2) - dist;

	float m1 = r1 * r1;
	float m2 = r2 * r2;
	float total = m1 + m2;

	b1->pos.x -= nv.x * overlap * (m2 / total);
	b1->pos.y -= nv.y * overlap * (m2 / total);

	b2->pos.x += nv.x * overlap * (m1 / total);
	b2->pos.y += nv.y * overlap * (m1 / total);

	// Now we apply the velocities accordingly
	
	vector rv;
	rv.x = b2->vel.x - b1->vel.x;
	rv.y = b2->vel.y - b1->vel.y;

	float vdot = rv.x * nv.x + rv.y * nv.y;

	if(vdot > 0) return; // This means the balls are already moving away from each other
	
	// calculate the impluse
	
	float j = -(1.0f + BOUNCE_DAMPING) * vdot;
	j /= (1.0f / m1 + 1.0f / m2);

	vector iv;
	iv.x = j * nv.x;
	iv.y = j * nv.y;

	b1->vel.x -= iv.x / m1;
	b1->vel.y -= iv.y / m1;

	b2->vel.x += iv.x / m2;
	b2->vel.y += iv.y / m2;
}

void update_balls(ball *balls) {

	for (int k = 0; k < 3; k++) {
		for (int i = 0; i < BALL_COUNT; i++) {
			for (int j = i + 1; j < BALL_COUNT; j++) {
				resolve_collision(&balls[i], &balls[j]);
			}
		}
	}

	for (int i = 0; i < BALL_COUNT; i++) {

		ball* b = &balls[i];

		b->pos.x += b->vel.x;
		b->pos.y += b->vel.y;

		if(b->pos.x + b->rad >= X_BOUND) {
			b->pos.x = X_BOUND - b->rad;
			b->vel.x *= -BOUNCE_DAMPING;
		}

		if(b->pos.x - b->rad < 0) {
			b->pos.x = b->rad;
			b->vel.x *= -BOUNCE_DAMPING;
		}

	
		if (b->pos.y + b->rad >= Y_BOUND) {
			b->pos.y = Y_BOUND - b->rad;
			b->vel.y *= -BOUNCE_DAMPING;
		}

		if (b->pos.y - b->rad <= 0) {
			b->pos.y = b->rad;
			b->vel.y *= -BOUNCE_DAMPING;
		}

		b->vel.y += G;

	}

	
}

bool get_terminal_size() {

	struct winsize w;
	ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);

	if (w.ws_col != X_BOUND || w.ws_row != Y_BOUND) {
		X_BOUND = w.ws_col;
		Y_BOUND = w.ws_row;
		return true;
	}

	return false;
}

void resize_buff() {

	screen = realloc(screen, sizeof(pixel) * X_BOUND * Y_BOUND);
}

int main() {

	printf("\033[?25l");
	srand(time(NULL));

	get_terminal_size();
	resize_buff();


	for (int i = 0; i < BALL_COUNT; i++) {
		ball* b = &balls[i];

		b->pos.x = rand() % X_BOUND;
		b->pos.y = rand() % Y_BOUND;

		b->vel.x = (rand() % 3) - 1;
		b->vel.y = (rand() % 3) - 1;

		if (b->vel.x == 0 && b->vel.y == 0) b->vel.x = 1;

		b->rad = RAND_RANGE(BALL_RADIUS_MIN, BALL_RADIUS_MAX);
		//b->color = RAND_COLOR();
		b->color = 34; // blue
	}

	while (1) {

		if (get_terminal_size())
			resize_buff();

		update_balls(balls);
		clear_screen();
		draw_balls(balls);
		draw_screen();

		usleep(1000000 / FPS);
	}

	printf("\033[?25h");
	return 0;
}
