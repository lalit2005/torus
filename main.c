#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h>

#define X_POINT_CLOUD_SIZE 300
#define Y_POINT_CLOUD_SIZE 150
#define radius_a 20
// #define radius_b 2

struct termios original_termios; // origional settings

void enable_raw_mode() {
  if (tcgetattr(STDIN_FILENO, &original_termios) == -1) {
    perror("unable to get original terminal config");
  }
  struct termios raw = original_termios;
  raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
  raw.c_oflag &= ~(OPOST);
  raw.c_cflag |= CS8;
  raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
  tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
}

void disable_raw_mode() {
  tcsetattr(STDIN_FILENO, TCSAFLUSH, &original_termios);
}

void clear_screen() {
  write(STDOUT_FILENO, "\x1b[2J", sizeof("\x1b[2J"));
  write(STDOUT_FILENO, "\x1b[2;0H", sizeof("\x1b[2;0H"));
}

int point_cloud[X_POINT_CLOUD_SIZE][Y_POINT_CLOUD_SIZE] = {{0}};
int origin_x = X_POINT_CLOUD_SIZE / 2, origin_y = Y_POINT_CLOUD_SIZE / 2;

void calculate_torus_coordinates() {
  for (int theta = 0; theta < 360; theta++) {
    // point_cloud[origin_x + (int)((theta * POINT_CLOUD_SIZE / 360) *
    //                              cos(theta * M_PI / 180))]
    //            [origin_y + (int)((theta * POINT_CLOUD_SIZE / 360) *
    //                              sin(theta * M_PI / 180))] = 1;

    int x = origin_x + (int)(2.2 * radius_a * cos(theta * M_PI / 180));
    int y = origin_y + (int)(radius_a * sin(theta * M_PI / 180));
    // if (x < 0 || x > POINT_CLOUD_SIZE - 1 || y < 0 ||
    //     y > POINT_CLOUD_SIZE - 1) {
    //   printf("invalid point calculated, x: %d ; y: %d", x, y);
    //   exit(1);
    // }
    point_cloud[x][y] = 1;
    // printf("%d\n", origin_x + radius_a * (int)cos(theta * M_PI / 180));
  }
}

void print_point_cloud() {
  char c;
  for (int y = 0; y < Y_POINT_CLOUD_SIZE; y++) {
    for (int x = 0; x < X_POINT_CLOUD_SIZE; x++) {
      c = point_cloud[x][y] == 1 ? '#' : '.';
      write(STDOUT_FILENO, &c, 1);
    }
    write(STDOUT_FILENO, "\x1b[1E", sizeof("\x1b[1E"));
  }
}

void draw_torus() {
  calculate_torus_coordinates();
  print_point_cloud();
}

int main(int argc, char *argv[]) {
  enable_raw_mode();
  clear_screen();
  draw_torus();
  char c;
  while (read(STDIN_FILENO, &c, 1) > 0) {
    if (c == 'q') {
      clear_screen();
      disable_raw_mode();
      exit(0);
    }
    //  TODO: add keyboard controls
  }
  return 0;
}
