#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#include <time.h>

#define WIDTH 100
#define HEIGHT 40
#define PIPE_WIDTH 4
#define GAP_SIZE 6

typedef struct {
    float x, y;
    float velocity;
} Bird;

typedef struct {
    int x;
    int gap_y;
} Pipe;

void set_nonblocking_mode(int enable) {
    struct termios ttystate;
    tcgetattr(STDIN_FILENO, &ttystate);
    if (enable) {
        ttystate.c_lflag &= ~(ICANON | ECHO);
        ttystate.c_cc[VMIN] = 0;
        ttystate.c_cc[VTIME] = 0;
    } else {
        ttystate.c_lflag |= (ICANON | ECHO);
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &ttystate);
}

int kbhit() {
    struct timeval tv = { 0L, 0L };
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    return select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv);
}

void draw(Bird bird, Pipe pipe, int score, int started) {
    printf("\033[H");

    for (int i = 0; i < HEIGHT; i++) {
        for (int j = 0; j < WIDTH; j++) {
            if (i == 0 || i == HEIGHT - 1) {
                printf("\033[0;34m#\033[0m"); // Синие границы
            } else if (j == (int)bird.x && i == (int)bird.y) {
                printf("\033[1;33mO\033[0m"); // Тело птицы (желтое)
            } else if (j == (int)bird.x - 1 && i == (int)bird.y) {
                printf("\033[1;33m>\033[0m"); // Хвост птицы
            } else if (!started && i == HEIGHT / 2 - 2 && j >= WIDTH / 2 - 3 && j < WIDTH / 2 + 3) {
                char* title = "FLYPPY";
                printf("%c", title[j - (WIDTH / 2 - 3)]);
            } else if (!started && i == HEIGHT / 2 + 2 && j >= WIDTH / 2 - 7 && j < WIDTH / 2 + 8) {
                char* msg = "PRESS SPACE BAR";
                printf("%c", msg[j - (WIDTH / 2 - 7)]);
            } else if (j >= pipe.x && j < pipe.x + PIPE_WIDTH) {
                if (i < pipe.gap_y || i > pipe.gap_y + GAP_SIZE) {
                    printf("\033[0;32m"); // Зеленые трубы
                    if (i == pipe.gap_y - 1 || i == pipe.gap_y + GAP_SIZE + 1) {
                        // Рисуем расширение (шляпку) трубы
                        if (j == pipe.x) printf("[");
                        else if (j == pipe.x + PIPE_WIDTH - 1) printf("]");
                        else printf("=");
                    } else {
                        // Рисуем тело трубы
                        if (j == pipe.x || j == pipe.x + PIPE_WIDTH - 1) printf("|");
                        else printf("#");
                    }
                    printf("\033[0m");
                } else {
                    printf(" ");
                }
            } else {
                printf(" ");
            }
        }
        printf("\n");
    }
    printf("Score: %d   (Press 'q' to quit, 'Space' to jump)\n", score);
}

int main() {
    Bird bird = {10, HEIGHT / 2, 0};
    Pipe pipe = {WIDTH - 5, 5};
    int score = 0;
    int game_over = 0;
    float gravity = 0.15;
    float jump_strength = -1.2;
    int started = 0;
    time_t start_time;

    srand(time(NULL));
    set_nonblocking_mode(1);
    
    printf("\033[2J");


    start_time = time(NULL);

    while (!game_over) {
        if (kbhit()) {
            char c = getchar();
            if (c == ' ') {
                started = 1;
                bird.velocity = jump_strength;
            } else if (c == 'q') {
                break;
            }
        }

        if (!started && (time(NULL) - start_time) >= 3) {
            started = 1;
        }

        if (started) {
            bird.velocity += gravity;
            bird.y += bird.velocity;

            pipe.x--;
            if (pipe.x + PIPE_WIDTH < 0) {
                pipe.x = WIDTH;
                pipe.gap_y = 2 + rand() % (HEIGHT - GAP_SIZE - 4);
                score++;
            }
        } else {
            bird.y = HEIGHT / 2;
            bird.velocity = 0;
        }

        if (bird.y <= 0 || bird.y >= HEIGHT - 1) {
            game_over = 1;
        }
        if ((int)bird.x >= pipe.x && (int)bird.x < pipe.x + PIPE_WIDTH) {
            if ((int)bird.y < pipe.gap_y || (int)bird.y > pipe.gap_y + GAP_SIZE) {
                game_over = 1;
            }
        }

        draw(bird, pipe, score, started);

        usleep(33000);
    }

    set_nonblocking_mode(0);
    printf("\n\033[1;31mGame Over! Final Score: %d\033[0m\n", score);

    return 0;
}