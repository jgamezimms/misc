/* SPDX-License-Identifier: Apache-2.0 */
#include "../design.h"
#include <stdlib.h>
#include <string.h>
#include <zephyr/sys/util.h>

/* Built-in procedural motifs, intentionally kept at low RGB levels. */
static uint32_t frame;
#define RGB(r_, g_, b_) ((struct led_rgb){.r=(r_), .g=(g_), .b=(b_)})
#define PUT(x,y,c) do { if ((unsigned)(x) < MATRIX_COLS && (unsigned)(y) < MATRIX_ROWS) p[y][x] = (c); } while (0)
static inline unsigned triangle(unsigned v, unsigned half)
{
	v %= 2 * half;
	return v <= half ? v : 2 * half - v;
}
static inline unsigned hash(uint32_t n)
{
	n ^= n >> 16; n *= 0x7feb352dU; n ^= n >> 15;
	return n;
}
uint32_t design_render(struct led_rgb p[MATRIX_ROWS][MATRIX_COLS])
{
	uint32_t t = frame++;
	memset(p, 0, sizeof(struct led_rgb) * MATRIX_PIXELS);
#if defined(CONFIG_LED_DESIGN_ADVENT_CANDLES)
	for (int i = 0; i < 4; i++) {
		int x = 1 + i * 4;
		for (int y = 8; y <= 13; y++) {
			PUT(x, y, RGB(30, 2, 4)); PUT(x + 1, y, RGB(46, 5, 6));
		}
		PUT(x, 7, RGB(12, 6, 2));
		if (i < CONFIG_LED_ADVENT_CANDLES_COUNT) {
			unsigned a = 40 + hash(t + i * 23) % 25;
			PUT(x, 6, RGB(a, a / 3, 0)); PUT(x, 5, RGB(a, a * 2 / 3, 2));
			PUT(x + hash(t / 3 + i) % 2, 4, RGB(a, a / 2, 0));
		}
	}
	for (int x = 0; x < 17; x++) PUT(x, 15, RGB(x % 4 == 0 ? 30 : 0, 20, 2));
#elif defined(CONFIG_LED_DESIGN_SNOWMAN)
	for (int y = 0; y < 17; y++) for (int x = 0; x < 17; x++) {
		int dx=x-8, a=y-5, b=y-11;
		if (dx*dx+a*a <= 8 || dx*dx+b*b <= 16) PUT(x,y,RGB(34,40,48));
	}
	for (int x=5;x<=11;x++) { PUT(x,2,RGB(5,9,20)); PUT(x,7,RGB(48,2,3)); }
	for (int x=6;x<=10;x++) for(int y=0;y<2;y++) PUT(x,y,RGB(5,9,20));
	PUT(7,4,RGB(0,0,0)); PUT(9,4,RGB(0,0,0)); PUT(8,5,RGB(50,15,0));
	PUT(10,8,RGB(48,2,3)); PUT(10,9,RGB(48,2,3));
	for (int y=10;y<=14;y+=2) PUT(8,y,RGB(3,5,8));
	for (int x=0;x<17;x++) PUT(x,16,RGB(9,12,16));
	for (int i=0;i<12;i++) { unsigned x=hash(i+1)%17,y=(hash(i+30)+t/(1+i%3))%17; if(!(p[y][x].r||p[y][x].g||p[y][x].b)) PUT(x,y,RGB(8,12,20)); }
#elif defined(CONFIG_LED_DESIGN_STAR)
	static const char *const shape[]={"........*........","........*........",".......***.......",".......***.......","......*****......","..*************..","...***********...","....*********....",".....*******.....","....*********....","....*********....","...****...****...","...**.......**..."};
	unsigned a=32+triangle(t,24);
	for (int y=0;y<(int)ARRAY_SIZE(shape);y++) for (int x=0;x<17;x++) if(shape[y][x]=='*') PUT(x,y+2,RGB(a,a*3/4,3));
#elif defined(CONFIG_LED_DESIGN_AURORA)
	for (int x=0;x<17;x++) {
		int center=3+triangle(x*2+t/3,10);
		for (int y=0;y<17;y++) {
			int a=MAX(0, 50-12*abs(y-center));
			int b=MAX(0, 42-11*abs(y-center-3));
			PUT(x,y,RGB(b/2,a+b/5,a/2+b));
		}
	}
#elif defined(CONFIG_LED_DESIGN_FIRE)
	for (int x=0;x<17;x++) {
		int h=5+triangle(x*3+t,8)+hash(t*17+x)%3;
		for (int y=0;y<17;y++) { int a=CLAMP((h-16+y)*9,0,64); PUT(x,y,RGB(a,a*a/90,a/18)); }
	}
#elif defined(CONFIG_LED_DESIGN_NEW_YEAR)
	static const char *const digits[3][5]={{"111","001","111","100","111"},{"111","101","101","101","111"},{"111","001","001","001","001"}};
	const int d[]={0,1,0,2};
	for(int i=0;i<4;i++) for(int y=0;y<5;y++) for(int x=0;x<3;x++) if(digits[d[i]][y][x]=='1') PUT(1+4*i+x,6+y,RGB(48,35,3));
	for (int i=0;i<14;i++) { unsigned x=hash(t/3+i)%17,y=hash(t/3+i+50)%17; if(!p[y][x].r) PUT(x,y,RGB(i%3==0?35:0,i%3==1?35:0,i%3==2?35:0)); }
#elif defined(CONFIG_LED_DESIGN_HEART)
	static const char *const shape[]={"01100110","11111111","11111111","11111111","01111110","00111100","00011000"};
	unsigned a=32+triangle(t,24);
	for(int y=0;y<7;y++) for(int x=0;x<8;x++) if(shape[y][x]=='1') for(int dy=0;dy<2;dy++) for(int dx=0;dx<2;dx++) PUT(1+2*x+dx,2+2*y+dy,RGB(a,3,a/5));
#endif
	return CONFIG_SAMPLE_LED_UPDATE_DELAY;
}
