/* sineland.cpp -- land as a sum of sine waves; nothing uses it (Ghidra segment 2e50,
 * from 0ee9 on).
 *
 *     BCC -c -ml -N -v -vi sineland.cpp
 *
 * A source file of its own: its variable g_wave_count (322c) lies behind the constants
 * of guidance.cpp, and the compiler puts the variables of a file before its constants.
 */
#include <math.h>
#include "land.h"

extern int  random_below(int n);                                /* 0x2bf9:048b */
extern double random_gauss();                                   /* 0x2bf9:0275 */

int  g_wave_count = 4;                  /* 0x322c */
double g_wave_frequency[10];            /* 0xcf90 */
double g_wave_height[10];               /* 0xcfe0 */
double g_wave_phase[10];                /* 0xd030 */

/* sine_land_choose_waves (2e50:0ee9): unused */
void sine_land_choose_waves(int width, int height)
{
    double lowest, frequency, highest;
    int smallest, most, shortest;
    int rest;

    smallest = 10;
    most = 5;
    shortest = 10;
    lowest = 3.14159 / (width * 2);
    highest = 6.28318 / shortest;
    do {
        frequency = lowest * 4.0;
        rest = height - 30;
        for (g_wave_count = 0; rest > smallest && g_wave_count < most; g_wave_count++) {
            g_wave_height[g_wave_count] = random_gauss() * rest * 0.5;
            do
                g_wave_frequency[g_wave_count] = random_gauss() * frequency;
            while (g_wave_frequency[g_wave_count] < lowest
                   || g_wave_frequency[g_wave_count] > highest);
            g_wave_phase[g_wave_count] = random_below(300);
            rest = rest - g_wave_height[g_wave_count] * 2.0;
            frequency *= 4.0;
        }
    } while (g_wave_count < 2);
    return;
}

class SineLand : public LandGenerator {
public:
    virtual void draw(int left, int bottom, int right, int top);
    virtual int is_file();
    virtual char *get_name();
};

/* land_draw_sines (2e50:1037): unused */
void SineLand::draw(int left, int bottom, int right, int top)
{
    int range;
    int n, base;
    double y;
    int i, j;

    sine_land_choose_waves(right - left + 1, bottom - top + 1);
    y = g_wave_height[0];
    for (i = 1; i < g_wave_count; i++)
        y += g_wave_height[i];
    range = bottom - top - 20 - 2.0 * y;
    base = random_below(range) + (top + y);
    n = 0;
    if (direction == 1)
        for (i = left; i <= right; i++) {
            n++;
            y = base;
            for (j = 0; j < g_wave_count; j++)
                y += sin(g_wave_frequency[j] * (g_wave_phase[j] + n)) * g_wave_height[j];
            draw_column(i, y);
        }
    else
        for (i = right; i >= left; i--) {
            n++;
            y = base;
            for (j = 0; j < g_wave_count; j++)
                y += sin(g_wave_frequency[j] * (g_wave_phase[j] + n)) * g_wave_height[j];
            draw_column(i, y);
        }
    return;
}
