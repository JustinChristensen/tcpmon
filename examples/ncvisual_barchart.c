#include <notcurses/notcurses.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define RGBA(r, g, b, a) ((uint32_t)(a) << 24 | (uint32_t)(b) << 16 | (uint32_t)(g) << 8 | (uint32_t)(r))

static uint32_t rgba3[10000] = {
    RGBA(0xFF, 0x00, 0x00, 0xFF), // Red
    RGBA(0x00, 0xFF, 0x00, 0xFF), // Green
    RGBA(0x00, 0x00, 0xFF, 0xFF), // Blue

    RGBA(0xFF, 0xFF, 0x00, 0xFF), // Yellow
    RGBA(0xFF, 0x00, 0xFF, 0xFF), // Magenta
    RGBA(0x00, 0xFF, 0xFF, 0xFF), // Cyan

    RGBA(0xFF, 0xFF, 0xFF, 0xFF), // White
    RGBA(0x7F, 0x7F, 0x7F, 0xFF), // Gray
    RGBA(0xFF, 0x7F, 0x7F, 0xFF), // Light Red
};

struct ncvisual *ncvisual_demo(struct notcurses *nc, struct ncplane *p, char const *filename) {
    struct ncvisual* ncv = NULL;
    if (filename) {
        ncv = ncvisual_from_file(filename);
    } else {
        // ncv = ncvisual_from_rgba(rgba1, 1, sizeof *rgba1, 1);
        // ncv = ncvisual_from_rgba(rgba2, 2, 2 * sizeof *rgba2, 2);
        ncv = ncvisual_from_rgba(rgba3, 3, 3 * sizeof *rgba3, 3);
    }

    if (!ncv) {
        fprintf(stderr, "Failed to load visual\n");
        notcurses_stop(nc);
        return NULL;
    }

    struct ncplane *blitplane = ncvisual_blit(nc, ncv, &(struct ncvisual_options) {
        // .n = p,
        .scaling = NCSCALE_STRETCH,
        // .blitter = NCBLIT_2x2,
        // .blitter = NCBLIT_4x2,
        // .blitter = NCBLIT_8x1,
        // .blitter = NCBLIT_BRAILLE,
        .blitter = NCBLIT_PIXEL,
        // .flags = NCVISUAL_OPTION_CHILDPLANE
    });

    if (!blitplane) {
        ncvisual_destroy(ncv);
        notcurses_stop(nc);
        return NULL;
    }

    // fprintf(stderr, "blitplane %p, blitplane parent %p, blitplane parent parent %p, stdplane %p\n", blitplane, ncplane_parent(blitplane), ncplane_parent(ncplane_parent(blitplane)), p);
    ncplane_reparent(blitplane, p);

    return ncv;
}

int main(int argc, char *argv[]) {
    struct notcurses_options ncopts = {
        // .flags = NCOPTION_SUPPRESS_BANNERS,
    };

    struct notcurses* nc = notcurses_init(&ncopts, NULL);

    if (!nc) {
        return EXIT_FAILURE;
    }

    // ncpixelimpl_e pixel_impl = notcurses_check_pixel_support(nc);

    // printf("Pixel support level: %d\n", pixel_impl);

    struct ncplane* ncp = notcurses_stdplane(nc);

    unsigned dimy, dimx;
    ncplane_dim_yx(ncp, &dimy, &dimx);

    struct ncvisual* ncv = ncvisual_demo(nc, ncp, argc > 1 ? argv[1] : NULL);

    notcurses_render(nc);
    
    sleep(60);

    ncvisual_destroy(ncv);
    notcurses_stop(nc);

    return EXIT_SUCCESS;
}
