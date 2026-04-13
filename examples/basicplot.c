#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define WIDTH 80   // Terminal columns
#define HEIGHT 20  // Terminal rows
#define V_RES (HEIGHT * 4)
#define H_RES (WIDTH * 2)

// Map local x,y (0-1, 0-3) to Braille bit offset
const int pix_map[4][2] = {
    {0x01, 0x08},
    {0x02, 0x10},
    {0x04, 0x20},
    {0x40, 0x80}
};

void encode_braille(int canvas[HEIGHT][WIDTH]) {
    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            // Braille Unicode starts at U+2800
            int code = 0x2800 + canvas[y][x];
            // Output UTF-8 manually
            putchar(0xE0 | (code >> 12));
            putchar(0x80 | ((code >> 6) & 0x3F));
            putchar(0x80 | (code & 0x3F));
        }
        putchar('\n');
    }
}

int main() {
    int canvas[HEIGHT][WIDTH] = {0};
    double mock_rss;

    for (int x = 0; x < H_RES; x++) {
        // Mock data: RSS fluctuation (0 to V_RES-1)
        mock_rss = (V_RES / 2.0) + (V_RES / 3.0) * sin(x * 0.1) + (rand() % 4);
        int y_limit = (int)mock_rss;

        // Fill area chart from bottom up to y_limit
        for (int y = 0; y < y_limit && y < V_RES; y++) {
            int char_y = (V_RES - 1 - y) / 4;
            int char_x = x / 2;
            int dot_y = (V_RES - 1 - y) % 4;
            int dot_x = x % 2;

            if (char_y >= 0 && char_y < HEIGHT) {
                canvas[char_y][char_x] |= pix_map[dot_y][dot_x];
            }
        }
    }

    printf("RSS Usage Over Time (High-Res Area Chart):\n");
    encode_braille(canvas);

    return 0;
}