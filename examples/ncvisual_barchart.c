#include <notcurses/notcurses.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

int main(void) {
    struct notcurses_options ncopts = {
        .flags = NCOPTION_SUPPRESS_BANNERS,
    };
    struct notcurses* nc = notcurses_init(&ncopts, NULL);
    if (!nc) {
        return EXIT_FAILURE;
    }

    struct ncplane* ncp = notcurses_stdplane(nc);
    unsigned dimy, dimx;
    ncplane_dim_yx(ncp, &dimy, &dimx);

    // We want 3 bars, each taking 1/3 of the plane's width.
    // However, ncvisual works with pixels (or RGBA data) that then get rendered.
    // If we want to use ncvisual, we need to provide a buffer of RGBA pixels.
    
    // Let's determine the size of our visual. 
    // Notcurses can render with sub-pixel resolution using different blitters.
    // A common blitter is NCBLIT_2x2 or NCBLIT_3x2.
    // To make it simple, let's use a scale that maps well to cells if possible,
    // but ncvisual is designed to handle the scaling.
    
    int visual_width = dimx * 2; // Assuming 2x2 blit for some resolution
    int visual_height = dimy * 2;
    
    uint32_t* rgba = calloc(visual_width * visual_height, sizeof(uint32_t));
    if (!rgba) {
        notcurses_stop(nc);
        return EXIT_FAILURE;
    }

    // Data points: (0, 1), (1, 2), (2, 3) representing (x, y)
    // Range y is 0..3, Range x is 0..2 (3 bars)
    float values[] = {1.0f, 2.0f, 3.0f};
    int num_bars = 3;
    int bar_v_w = visual_width / num_bars;

    for (int i = 0; i < num_bars; i++) {
        // Map value 0..3 to 0..visual_height
        int bar_v_h = (int)((values[i] / 3.0f) * visual_height);
        
        // Define bar horizontal bounds
        int x_start = i * bar_v_w;
        int x_end = (i == num_bars - 1) ? visual_width : (i + 1) * bar_v_w;

        // Colors for each bar (ABGR format typically used by notcurses on little-endian)
        uint32_t color = 0;
        if (i == 0) color = 0xFF0000FF;      // Red (R=FF, G=00, B=00, A=FF)
        else if (i == 1) color = 0xFF00FF00; // Green (R=00, G=FF, B=00, A=FF)
        else if (i == 2) color = 0xFFFF0000; // Blue (R=00, G=00, B=FF, A=FF)

        // Fill bar from bottom up
        for (int y = visual_height - 1; y >= visual_height - bar_v_h; y--) {
            for (int x = x_start; x < x_end; x++) {
                rgba[y * visual_width + x] = color;
            }
        }
    }

    struct ncvisual* ncv = ncvisual_from_rgba(rgba, visual_height, visual_width * sizeof(uint32_t), visual_width);
    if (!ncv) {
        free(rgba);
        notcurses_stop(nc);
        return EXIT_FAILURE;
    }

    struct ncvisual_options vopts = {
        .n = ncp,
        .blitter = NCBLIT_2x2, // Use 2x2 blitting
        .scaling = NCSCALE_STRETCH,
    };

    if (!ncvisual_blit(nc, ncv, &vopts)) {
        ncvisual_destroy(ncv);
        free(rgba);
        notcurses_stop(nc);
        return EXIT_FAILURE;
    }

    notcurses_render(nc);
    sleep(60);

    ncvisual_destroy(ncv);
    free(rgba);
    notcurses_stop(nc);

    return EXIT_SUCCESS;
}
