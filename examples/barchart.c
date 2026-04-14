#include <sys/ioctl.h>
#include <unistd.h>
#include <time.h>
#include <stdlib.h>
#include <notcurses/notcurses.h>
#include <vec.h>

struct sample {
    struct timespec ts;    
    int value;
};

int main(int argc, char *argv[]) {
    struct notcurses_options ncopts = {
        .flags = NCOPTION_SUPPRESS_BANNERS | NCOPTION_NO_ALTERNATE_SCREEN,
    };

    struct notcurses* nc = notcurses_init(&ncopts, NULL);
    if (!nc) {
        return EXIT_FAILURE;
    }

    // struct ncplane* ncp = notcurses_stdplane(nc);
    // unsigned dimy, dimx;
    // ncplane_dim_yx(ncp, &dimy, &dimx);

    struct vec samples;

    vec_init(sizeof(struct sample), &samples);

    srand(time(NULL));

    for (int i = 0; i < 5; i++) {
        struct sample s;
        if (clock_gettime(CLOCK_REALTIME, &s.ts) != 0) {
            perror("clock_gettime");
            break;
        }
        s.value = (rand() % 100) + 1;
        vec_push(&s, &samples);
        sleep(1);
    }

    struct vec_iter iter;
    vec_iter_init(&samples, &iter);
    struct sample *s;
    while (vec_iter_next((void **)&s, &iter)) {
        printf("%ld.%09ld: %d\n", s->ts.tv_sec, s->ts.tv_nsec, s->value);
    }

    vec_free(&samples, NULL, NULL);

    notcurses_stop(nc);

    return 0;
}
