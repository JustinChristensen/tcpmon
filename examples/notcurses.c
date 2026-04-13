#include <notcurses/notcurses.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>
#include <uchar.h>

// nccell_load(ncp, &ul, "┏");
// nccell_load(ncp, &ur, "┓");
// nccell_load(ncp, &ll, "┗");
// nccell_load(ncp, &lr, "┛");
// nccell_load(ncp, &hl, "━");
// nccell_load(ncp, &vl, "┃");

void draw_border(struct ncplane *ncp) {
    // uint64_t channels = NCCHANNEL_INITIALIZER(0xBC, 0x13, 0xFE);
    uint64_t channels = 0;
    ncchannels_set_fg_rgb(&channels, 0xBC13FE); // Purple border
    nccell ul, ur, ll, lr, hl, vl;
    nccells_light_box(ncp, 0, channels, &ul, &ur, &ll, &lr, &hl, &vl);
    ncplane_perimeter(ncp, &ul, &ur, &ll, &lr, &hl, &vl, 0);
}

int print_y_axis(struct ncplane* ncp) {
    unsigned dimy, dimx;
    ncplane_dim_yx(ncp, &dimy, &dimx);

    int y = 0;
    for (; y <= dimy - 4; y++) {
        if (y % 4 == 0) {
            ncplane_printf_yx(ncp, y, 0, "%4d ┤", y * 40);
        } else {
            ncplane_putwc_yx(ncp, y, 5, U'│');
        }
    }

    ncplane_putwc_yx(ncp, y, 5, U'└');

    return 0;
}

int print_x_axis(struct ncplane* ncp) {
    unsigned dimy, dimx;
    ncplane_dim_yx(ncp, &dimy, &dimx);

    for (int x = 6; x <= dimx - 6; x++) {
        if (x % 20 == 0) {
            ncplane_putwc_yx(ncp, dimy - 3, x, U'┬');
        } else {
            ncplane_putwc_yx(ncp, dimy - 3, x, U'─');
        }
    }
    return 0;
}

void draw_responsive_yaxis(struct ncplane* ncp, double min, double max) {
    ncplane_erase(ncp);
    
    unsigned rows, cols;
    ncplane_dim_yx(ncp, &rows, &cols);
    
    if (rows < 2) return; // Insufficient space

    // Configuration
    const int tick_spacing = 4; // Minimum rows between ticks
    int num_ticks = rows / tick_spacing;
    if (num_ticks < 2) num_ticks = 2;

    double range = max - min;
    uint64_t channels = 0;
    ncchannels_set_fg_rgb(&channels, 0x00FF00); // Green axis

    // Draw the tick label (aligned to the right of the label area, left of axis)
    ncplane_set_channels(ncp, channels);

    for (int i = 0; i < num_ticks; i++) {
        // Calculate row: 0 is top (max value), rows-1 is bottom (min value)
        int y = (i * (rows - 1)) / (num_ticks - 1);
        
        // Interpolate value
        double val = max - ((double)i / (num_ticks - 1)) * range;

        // Draw the tick mark (Unicode: Box Drawings Light Vertical and Left)
        // Positioned at the last column of the plane
        ncplane_printf_yx(ncp, y, cols - 7, "%6.1f ┤", val);
    }

    // Fill the last column with vertical line characters
    nccell c = NCCELL_TRIVIAL_INITIALIZER;
    nccell_load_ucs32(ncp, &c, U'│');

    nccell_set_fg_rgb(&c, 0x00FF00);
    // ncplane_cursor_move_yx(ncp, 0, cols - 1);
    // ncplane_vline(ncp, &c, rows);
}

int main(void) {
    // 1. Initialize Notcurses
    struct notcurses_options ncopts = {
        // .flags = NCOPTION_NO_ALTERNATE_SCREEN, // Keep output in scrollback
    };
    struct notcurses* nc = notcurses_init(&ncopts, NULL);
    struct ncplane* ncp = notcurses_stdplane(nc);

    unsigned rows, cols;
    ncplane_dim_yx(ncp, &rows, &cols);

    struct ncplane* middle_box = ncplane_create(ncp, &(struct ncplane_options) { 
        .rows = rows - 6, .cols = cols - 30, .y = 3, .x = 15 
    });

    struct ncuplot *plot = ncuplot_create(middle_box, &(struct ncplot_options) {
        .rangex = 5,
        .gridtype = NCBLIT_1x1
    }, 0, 500);

    if (!plot) return EXIT_FAILURE;

    ncuplot_add_sample(plot, 0, 100);
    ncuplot_add_sample(plot, 1, 200);
    ncuplot_add_sample(plot, 2, 300);
    ncuplot_add_sample(plot, 3, 500);

    draw_border(middle_box);

    notcurses_render(nc);

    sleep(60);

    ncuplot_destroy(plot);
    notcurses_stop(nc);

    return 0;
}