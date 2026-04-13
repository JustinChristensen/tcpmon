#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <time.h>

#define MAX_SAMPLES 1024
#define REFRESH_INTERVAL_US 500000 // 500ms

typedef struct {
    double timestamp;
    double value;
} Sample;

Sample samples[MAX_SAMPLES];
int total_samples = 0;
int term_width = 80;
int term_height = 24;

void update_term_size(int sig) {
    struct winsize w;
    ioctl(STDOUT_FILENO, TIOCGWINSZ, &w);
    term_width = w.ws_col;
    term_height = w.ws_row;
    (void)sig; // Silence warning
}

void clear_screen() {
    printf("\033[H\033[J");
}

void hide_cursor() {
    printf("\033[?25l");
}

void show_cursor() {
    printf("\033[?25h");
}

void move_cursor(int x, int y) {
    printf("\033[%d;%dH", y, x);
}

void cleanup(int sig) {
    show_cursor();
    clear_screen();
    move_cursor(1, 1);
    exit(0);
    (void)sig;
}

// Function to draw a vertical bar using Unicode block characters
const char* get_block_char(double height_frac) {
    if (height_frac <= 0.0) return " ";
    if (height_frac <= 0.125) return " ";
    if (height_frac <= 0.25) return "▂";
    if (height_frac <= 0.375) return "▃";
    if (height_frac <= 0.5) return "▄";
    if (height_frac <= 0.625) return "▅";
    if (height_frac <= 0.75) return "▆";
    if (height_frac <= 0.875) return "▇";
    return "█";
}

void render() {
    clear_screen();
    
    const char *title = "Cumulative Transferred Bytes over Time (POC)";
    int title_len = strlen(title);
    move_cursor((term_width - title_len) / 2, 1);
    printf("\033[1;36m%s\033[0m", title);

    int plot_left = 10;
    int plot_right = term_width - 2;
    int plot_top = 3;
    int plot_bottom = term_height - 3;
    int plot_width = plot_right - plot_left + 1;
    int plot_height = plot_bottom - plot_top + 1;

    if (plot_width <= 0 || plot_height <= 0) return;

    // Find max value for scaling
    double max_val = 0;
    for (int i = 0; i < total_samples; i++) {
        if (samples[i].value > max_val) max_val = samples[i].value;
    }
    if (max_val == 0) max_val = 1.0;

    // Draw Y-axis
    for (int y = plot_top; y <= plot_bottom; y++) {
        move_cursor(plot_left - 1, y);
        printf("│");
    }
    // Y-axis labels and ticks (6 ticks)
    for (int i = 0; i < 6; i++) {
        int y = plot_bottom - (i * plot_height / 5);
        if (y < plot_top) y = plot_top;
        move_cursor(1, y);
        printf("%8.0f ┤", (max_val * i / 5.0));
    }

    // Draw X-axis
    move_cursor(plot_left - 1, plot_bottom + 1);
    printf("└");
    for (int x = plot_left; x <= plot_right; x++) {
        printf("─");
    }

    // X-axis ticks (6 ticks)
    if (total_samples > 0) {
        double last_ts = samples[total_samples - 1].timestamp;
        for (int i = 0; i < 6; i++) {
            int x_pos = plot_left + (i * (plot_width - 1) / 5);
            move_cursor(x_pos, plot_bottom + 1);
            printf("┴");
            
            // Calculate timestamp for this tick
            // last_ts is current, we want to show a window.
            // But we only have data for total_samples.
            // Let's divide the plot_width into 5 segments.
            double tick_ts;
            if (total_samples < plot_width) {
                 tick_ts = samples[0].timestamp + (i * (last_ts - samples[0].timestamp) / 5.0);
            } else {
                 tick_ts = last_ts - 30.0 + (i * 30.0 / 5.0);
            }

            time_t raw_time = (time_t)tick_ts;
            struct tm *time_info = localtime(&raw_time);
            char time_str[9];
            strftime(time_str, sizeof(time_str), "%H:%M:%S", time_info);
            
            move_cursor(x_pos - 4, plot_bottom + 2);
            printf("%s", time_str);
        }
    }

    // Plot bars: Iterate over each column of the plot area
    double current_time = (total_samples > 0) ? samples[total_samples - 1].timestamp : 0;
    double t_end = current_time;
    double t_start = t_end - 30.0;

    for (int col = 0; col < plot_width; col++) {
        double col_ts_start = t_start + ((double)col / plot_width) * 30.0;
        
        // Find the sample that covers this timestamp
        double val = 0;
        int found = 0;
        
        // Since it's cumulative, we want the "latest known value" at col_ts_start
        for (int i = 0; i < total_samples; i++) {
            if (samples[i].timestamp <= col_ts_start) {
                val = samples[i].value;
                found = 1;
            } else {
                // This sample is in the future relative to this column
                break;
            }
        }
        
        if (found) {
            double norm_height = (val / max_val) * plot_height;
            int full_blocks = (int)norm_height;
            double partial_block = norm_height - full_blocks;

            for (int y = 0; y < full_blocks; y++) {
                move_cursor(plot_left + col, plot_bottom - y);
                printf("\033[32m█\033[0m");
            }
            if (full_blocks < plot_height) {
                move_cursor(plot_left + col, plot_bottom - full_blocks);
                printf("\033[32m%s\033[0m", get_block_char(partial_block));
            }
        } else {
            // Fill with empty space to clear previous relics if not using clear_screen (though we are)
            for (int y = 0; y <= plot_height; y++) {
                move_cursor(plot_left + col, plot_bottom - y);
                printf(" ");
            }
        }
    }

    fflush(stdout);
}

int main() {
    signal(SIGWINCH, update_term_size);
    signal(SIGINT, cleanup);
    signal(SIGTERM, cleanup);
    update_term_size(0);
    hide_cursor();

    double cumulative_bytes = 0;
    srand(time(NULL));
    time_t base_time = time(NULL);

    while (1) {
        // Generate mock data (linear increase with random jitter)
        cumulative_bytes += (rand() % 1000) + 100;
        
        double current_ts = (double)base_time + (total_samples * (REFRESH_INTERVAL_US / 1000000.0));
        
        if (total_samples < MAX_SAMPLES) {
            samples[total_samples].value = cumulative_bytes;
            samples[total_samples].timestamp = current_ts;
            total_samples++;
        } else {
            // Shift data
            for (int i = 0; i < MAX_SAMPLES - 1; i++) {
                samples[i] = samples[i+1];
            }
            samples[MAX_SAMPLES - 1].value = cumulative_bytes;
            samples[MAX_SAMPLES - 1].timestamp = current_ts;
        }

        render();
        usleep(REFRESH_INTERVAL_US);
    }

    show_cursor();
    return 0;
}
