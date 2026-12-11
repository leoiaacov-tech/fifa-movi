// FUTBOL PS1 - Etapa 1: cancha, 2 jugadores, balon, goles, marcador
#include <stdint.h>
#include <psxgpu.h>
#include <psxpad.h>
#include <psxapi.h>

#define W 320
#define H 240
#define OT_LEN 16
#define BUF_LEN 16384

// Cancha (en pixeles)
#define FX0 20
#define FX1 300
#define FY0 20
#define FY1 220
#define GY0 95
#define GY1 145

typedef struct {
	DISPENV disp;
	DRAWENV draw;
	uint32_t ot[OT_LEN];
	uint8_t buf[BUF_LEN];
} RenderBuffer;

static RenderBuffer bufs[2];
static RenderBuffer *cur;
static uint8_t *nextpri;
static int active = 0;

static uint8_t pad_buff[2][34];

// Posiciones en 1/16 de pixel
typedef struct { int x, y, fx, fy; } Player;
static Player pl[2];
static int bx, by, bvx, bvy;
static int score[2];

static void rect(int x, int y, int w, int h, int r, int g, int b, int z) {
	TILE *t = (TILE *)nextpri;
	setTile(t);
	setXY0(t, x, y);
	setWH(t, w, h);
	setRGB0(t, r, g, b);
	addPrim(&cur->ot[z], t);
	nextpri += sizeof(TILE);
}

// Digito de 7 segmentos
static const uint8_t SEG[10] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
static void digit(int x, int y, int n, int r, int g, int b) {
	uint8_t s = SEG[n % 10];
	if (s & 0x01) rect(x+2,  y,    8, 2, r,g,b, 0);
	if (s & 0x02) rect(x+10, y+2,  2, 8, r,g,b, 0);
	if (s & 0x04) rect(x+10, y+12, 2, 8, r,g,b, 0);
	if (s & 0x08) rect(x+2,  y+20, 8, 2, r,g,b, 0);
	if (s & 0x10) rect(x,    y+12, 2, 8, r,g,b, 0);
	if (s & 0x20) rect(x,    y+2,  2, 8, r,g,b, 0);
	if (s & 0x40) rect(x+2,  y+10, 8, 2, r,g,b, 0);
}

static void kickoff(void) {
	pl[0].x = 100 << 4; pl[0].y = 120 << 4; pl[0].fx = 1;  pl[0].fy = 0;
	pl[1].x = 220 << 4; pl[1].y = 120 << 4; pl[1].fx = -1; pl[1].fy = 0;
	bx = 160 << 4; by = 120 << 4; bvx = 0; bvy = 0;
}

static int btn(int p, uint16_t b) {
	PADTYPE *pad = (PADTYPE *)pad_buff[p];
	if (pad->stat != 0) return 0;
	return !(pad->btn & b);
}

static void update_player(int i) {
	Player *p = &pl[i];
	int dx = btn(i, PAD_RIGHT) - btn(i, PAD_LEFT);
	int dy = btn(i, PAD_DOWN) - btn(i, PAD_UP);
	if (dx || dy) {
		p->fx = dx; p->fy = dy;
		int sp = btn(i, PAD_CIRCLE) ? 48 : 32; // correr con O
		if (dx && dy) sp = sp * 11 / 16;
		p->x += dx * sp; p->y += dy * sp;
	}
	if (p->x < (FX0 + 4) << 4) p->x = (FX0 + 4) << 4;
	if (p->x > (FX1 - 4) << 4) p->x = (FX1 - 4) << 4;
	if (p->y < (FY0 + 4) << 4) p->y = (FY0 + 4) << 4;
	if (p->y > (FY1 - 4) << 4) p->y = (FY1 - 4) << 4;

	// contacto con balon
	int ddx = (bx - p->x) >> 4, ddy = (by - p->y) >> 4;
	if (ddx * ddx + ddy * ddy < 10 * 10) {
		int power = btn(i, PAD_CROSS) ? 128 : 44; // X = tiro
		int fx = p->fx, fy = p->fy;
		if (fx == 0 && fy == 0) fx = i ? -1 : 1;
		if (fx && fy) power = power * 11 / 16;
		bvx = fx * power; bvy = fy * power;
	}
}

static void update_ball(void) {
	bx += bvx; by += bvy;
	bvx -= bvx / 24; bvy -= bvy / 24;

	if (by < (FY0 + 3) << 4) { by = (FY0 + 3) << 4; bvy = -bvy; }
	if (by > (FY1 - 3) << 4) { by = (FY1 - 3) << 4; bvy = -bvy; }

	int inGoalY = (by >> 4) > GY0 && (by >> 4) < GY1;
	if (bx < (FX0 + 3) << 4) {
		if (inGoalY) { score[1]++; kickoff(); return; }
		bx = (FX0 + 3) << 4; bvx = -bvx;
	}
	if (bx > (FX1 - 3) << 4) {
		if (inGoalY) { score[0]++; kickoff(); return; }
		bx = (FX1 - 3) << 4; bvx = -bvx;
	}
}

static void draw_scene(void) {
	int i;
	// cesped a rayas
	for (i = 0; i < 7; i++)
		rect(FX0 + i * 40, FY0, 40, FY1 - FY0, i & 1 ? 30 : 38, i & 1 ? 130 : 145, i & 1 ? 40 : 50, 5);
	// fondo exterior
	rect(0, 0, W, H, 20, 90, 30, 6);
	// lineas
	rect(FX0, FY0, FX1 - FX0, 2, 255,255,255, 4);
	rect(FX0, FY1 - 2, FX1 - FX0, 2, 255,255,255, 4);
	rect(FX0, FY0, 2, FY1 - FY0, 255,255,255, 4);
	rect(FX1 - 2, FY0, 2, FY1 - FY0, 255,255,255, 4);
	rect(159, FY0, 2, FY1 - FY0, 255,255,255, 4);
	rect(148, 109, 24, 2, 255,255,255, 4);
	rect(148, 131, 24, 2, 255,255,255, 4);
	rect(148, 109, 2, 24, 255,255,255, 4);
	rect(170, 109, 2, 24, 255,255,255, 4);
	// areas
	rect(FX0, 70, 40, 2, 255,255,255, 4);
	rect(FX0, 168, 40, 2, 255,255,255, 4);
	rect(FX0 + 38, 70, 2, 100, 255,255,255, 4);
	rect(FX1 - 40, 70, 40, 2, 255,255,255, 4);
	rect(FX1 - 40, 168, 40, 2, 255,255,255, 4);
	rect(FX1 - 40, 70, 2, 100, 255,255,255, 4);
	// porterias
	rect(FX0 - 8, GY0, 8, GY1 - GY0, 200,200,200, 3);
	rect(FX1, GY0, 8, GY1 - GY0, 200,200,200, 3);
	// jugadores (sombra + cuerpo)
	for (i = 0; i < 2; i++) {
		int px = pl[i].x >> 4, py = pl[i].y >> 4;
		rect(px - 5, py + 4, 10, 3, 10, 70, 20, 2);
		if (i == 0) rect(px - 4, py - 7, 8, 12, 230, 40, 40, 1);
		else        rect(px - 4, py - 7, 8, 12, 50, 90, 240, 1);
		rect(px - 3, py - 11, 6, 5, 255, 210, 170, 1);
	}
	// balon
	rect((bx >> 4) - 2, (by >> 4) - 2, 5, 5, 255,255,255, 0);
	// marcador
	digit(130, 4, score[0], 255, 120, 120);
	digit(178, 4, score[1], 140, 170, 255);
	rect(156, 10, 8, 2, 255,255,255, 0);
}

int main(void) {
	ResetGraph(0);

	SetDefDrawEnv(&bufs[0].draw, 0, 0, W, H);
	SetDefDispEnv(&bufs[0].disp, 0, 0, W, H);
	SetDefDrawEnv(&bufs[1].draw, 0, H, W, H);
	SetDefDispEnv(&bufs[1].disp, 0, H, W, H);
	setRGB0(&bufs[0].draw, 0, 0, 0); bufs[0].draw.isbg = 1;
	setRGB0(&bufs[1].draw, 0, 0, 0); bufs[1].draw.isbg = 1;
	SetDispMask(1);

	InitPAD(pad_buff[0], 34, pad_buff[1], 34);
	StartPAD();
	ChangeClearPAD(0);

	kickoff();

	for (;;) {
		cur = &bufs[active];
		ClearOTagR(cur->ot, OT_LEN);
		nextpri = cur->buf;

		update_player(0);
		update_player(1);
		update_ball();
		draw_scene();

		DrawSync(0);
		VSync(0);
		PutDispEnv(&cur->disp);
		DrawOTagEnv(&cur->ot[OT_LEN - 1], &cur->draw);
		active ^= 1;
	}
	return 0;
}
