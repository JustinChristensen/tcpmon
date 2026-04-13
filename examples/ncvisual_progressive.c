#include <notcurses/notcurses.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>

int main(void) {
    struct notcurses_options ncopts = {
        .flags = NCOPTION_SUPPRESS_BANNERS | NCOPTION_NO_ALTERNATE_SCREEN,
    };
    struct notcurses* nc = notcurses_init(&ncopts, NULL);
    if (!nc) {
        return EXIT_FAILURE;
    }

    struct ncplane* ncp = notcurses_stdplane(nc);
    unsigned dimy, dimx;
    ncplane_dim_yx(ncp, &dimy, &dimx);

    struct ncplane* middle_box = ncplane_create(ncp, &(struct ncplane_options) { 
        .rows = dimy - 4, .cols = dimx - 30, .y = 2, .x = 15 
    });

    unsigned midy, midx;
    ncplane_dim_yx(middle_box, &midy, &midx);

    // Scaling factor for subpixels (e.g., NCBLIT_2x2)
    int v_w = midx;
    int v_h = midy;
    
    // Dataset: (0, 1), (1, 2), (2, 3), (3, 4), (4, 5)
    float full_dataset[] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f, 8.0f, 9.0f, 10.0f};
    int total_data_points = 10;

    // Progressive rendering loop: start with 1 bar, then 2, ..., up to total_data_points
    for (int num_bars = 1; num_bars <= total_data_points; num_bars++) {
        ncplane_erase(middle_box);
        
        uint32_t* rgba = calloc(v_w * v_h, sizeof *rgba);
        if (!rgba) break;

        // Determine current max value to map to 100% height
        float current_max = 0;
        for (int i = 0; i < num_bars; i++) {
            if (full_dataset[i] > current_max) current_max = full_dataset[i];
        }

        for (int i = 0; i < num_bars; i++) {
            // Map value relative to current_max to 0..v_h
            int bar_v_h = (int)((full_dataset[i] / current_max) * v_h);
            
            // Define bar horizontal bounds - using float logic for precision
            int x_start = (int)((float)i * v_w / num_bars);
            int x_end = (int)((float)(i + 1) * v_w / num_bars);

            // fprintf(stderr, "Rendering bar %d: value=%.1f, height=%d, x_start=%d, x_end=%d, v_w=%d\n", i, full_dataset[i], bar_v_h, x_start, x_end, v_w);

            // Generate a color based on index
            uint32_t color = 0xFF000000; // Alpha 255
            if (i % 3 == 0) color |= 0x000000FF;      // Red
            if (i % 3 == 1) color |= 0x0000FF00;      // Green
            if (i % 3 == 2) color |= 0x00FF0000;      // Blue
            if (i == 4) color = 0xFFFFFF00;           // Yellow/Cyan mix

            // Fill bar from bottom up
            for (int y = v_h - 1; y >= v_h - bar_v_h; y--) {
                for (int x = x_start; x < x_end; x++) {
                    rgba[y * v_w + x] = color;
                }
            }
        }

        struct ncvisual* ncv = ncvisual_from_rgba(rgba, v_h, v_w * sizeof *rgba, v_w);

        if (ncv) {
            struct ncvisual_options vopts = {
                .n = middle_box,
                .blitter = NCBLIT_8x1,
                // .blitter = NCBLIT_BRAILLE,
                // .flags = NCVISUAL_OPTION_BLEND
            };
            ncvisual_blit(nc, ncv, &vopts);
            notcurses_render(nc);
            ncvisual_destroy(ncv);
        }
        
        free(rgba);
        sleep(1);
    }


    sleep(60);

    ncplane_destroy(middle_box);

    notcurses_stop(nc);

    return EXIT_SUCCESS;
}
