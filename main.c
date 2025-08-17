#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#define radius_a 15
#define radius_b 5
#define TO_RAD(angle) angle *M_PI / 180

// the first char is the background
// const char *symbols = " .-;#";
const char *symbols = "  .:_,;*-=#@";

struct termios original_termios; // origional settings
int MAX_ROWS = 0;
int MAX_COLS = 0;
int MAX_HEIGHT = 15;
int ***point_cloud;
int **screen_canvas;
int origin_x, origin_y, origin_z;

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
  write(STDOUT_FILENO, "\x1b[1;1H", sizeof("\x1b[1;1H"));
}

void quit_program(int status) {
  clear_screen();
  disable_raw_mode();
  free(point_cloud[0][0]);
  free(point_cloud[0]);
  free(point_cloud);
  free(screen_canvas[0]);
  free(screen_canvas);
  exit(status);
}

int get_depth_int(int z) {
  int symbols_size = strlen(symbols);
  int n = (symbols_size * (z + 10) / (MAX_HEIGHT + 10));
  return n;
}

char get_depth_char(int n) {
  if (n > strlen(symbols)) {
    printf("invalid symbol code: %d\n", n);
    quit_program(1);
  }
  return symbols[n];
}

void calculate_torus_coordinates() {
  for (int theta = 0; theta < 360; theta++) {
    // SPIRAL COORDINATES
    // int s = (int)(theta * radius_a / 360);
    // int x = origin_x + (int)(2.2 * s * cos(theta * M_PI / 180));
    // int y = origin_y + (int)(s * sin(theta * M_PI / 180));
    // int z = 0;

    // CIRCLE COORDINATES
    // int x = origin_x + (int)(2.2 * radius_a * cos(theta * M_PI / 180));
    // int y = origin_y + (int)(radius_a * sin(theta * M_PI / 180));

    // SPHERE COORDINATES
    int pre_x = origin_x + (int)(radius_a * cos(TO_RAD(theta)));
    int pre_y = origin_y + (int)(radius_a * sin(TO_RAD(theta)));
    int x, y, z;
    for (int alpha = 0; alpha < 360; alpha++) {
      x = pre_x + (radius_b * cos(TO_RAD(alpha)) * cos(TO_RAD(theta)));
      y = pre_y + (radius_b * cos(TO_RAD(alpha)) * sin(TO_RAD(theta)));
      z = origin_z + (radius_b * sin(TO_RAD(alpha)));
      if (x < 0 || x > MAX_COLS - 1 || y < 0 || y > MAX_ROWS - 1 || z < 0 ||
          z > MAX_HEIGHT - 1) {
        printf("invalid point calculated, x: %d; y: %d; z: %d; MAX_COLS: %d; "
               "MAX_ROWS: %d; MAX_HEIGHT: %d;\n",
               x, y, z, MAX_COLS, MAX_ROWS, MAX_HEIGHT);
        printf("----------window size is not sufficient----------\n");
        quit_program(1);
      }
      point_cloud[x][y][z] = get_depth_int(z);
    }
  }
}

void render_to_screen_canvas(int focus, int d) {
  int u, v;
  for (int z = 0; z < MAX_HEIGHT; z++) {
    for (int x = 0; x < MAX_COLS; x++) {
      for (int y = 0; y < MAX_ROWS; y++) {
        if (point_cloud[x][y][z]) {
          // For point P(x0,y0,z0) and plane Ax+By+Cz+D=0, projected point P′
          // is: P′=P−Ax0+By0+Cz0+DA2+B2+C2⋅(A,B,C)
          //
          // This will give you the 2D coordinates of the projected points on
          // the plane

          // for orthogonal projection - top view
          // u = (focus * (x - origin_x)) / (z - origin_z + d) + origin_x;
          // v = (focus * (y - origin_y)) / (z - origin_z + d) + origin_y;
          u = (focus * x) / (z + d) + origin_x / 2;
          v = (focus * y) / (z + d) + origin_y / 2;
          screen_canvas[u][v] = get_depth_int(z);
        }
      }
    }
  }
}

void print_canvas() {
  int c;
  for (int y = 0; y < MAX_ROWS; y++) {
    for (int x = 0; x < MAX_COLS; x++) {
      c = get_depth_char(screen_canvas[x][y]);
      write(STDOUT_FILENO, &c, 1);
    }
    write(STDOUT_FILENO, "\x1b[1E", sizeof("\x1b[1E"));
  }
}

void print_point_cloud() {
  char c;
  for (int z = 0; z < MAX_HEIGHT; z++) {
    for (int y = 0; y < MAX_ROWS; y++) {
      for (int x = 0; x < MAX_COLS; x++) {
        c = get_depth_char(point_cloud[x][y][z]);
        write(STDOUT_FILENO, &c, 1);
      }
      write(STDOUT_FILENO, "\x1b[1E", sizeof("\x1b[1E"));
    }
    // sleep(1);
    usleep(1000);
    clear_screen();
  }
}

void initialize_point_cloud() {
  write(STDOUT_FILENO, "\x1b[9999;9999H",
        sizeof("\x1b[9999;9999H")); // move to end of screen
  write(STDOUT_FILENO, "\x1b[6n", sizeof("\x1b[6n"));
  char ch;
  char inp_str[100] = "";
  char ptr = 0;
  while ((ch = getchar()) != 'R') {
    if (ch == EOF)
      break;
    if (isprint(ch) > 0 && ptr + 1 < 100) {
      inp_str[ptr] = ch;
      ptr++;
    }
  }
  inp_str[ptr] = '\0';
  if (sscanf(inp_str, "[%d;%d", &MAX_ROWS, &MAX_COLS) == 2) {
    screen_canvas = malloc(MAX_COLS * sizeof(int *));
    screen_canvas[0] = malloc(MAX_ROWS * MAX_COLS * sizeof(int));
    for (int i = 0; i < MAX_COLS; i++) {
      screen_canvas[i] = screen_canvas[0] + i * MAX_ROWS;
    }
    memset(screen_canvas[0], 0, MAX_ROWS * MAX_COLS * sizeof(int));

    point_cloud = malloc((MAX_COLS) * sizeof(int **));
    point_cloud[0] = malloc(MAX_ROWS * MAX_COLS * sizeof(int *));
    point_cloud[0][0] = malloc(MAX_COLS * MAX_ROWS * MAX_HEIGHT * sizeof(int));
    memset(point_cloud[0][0], 0,
           MAX_COLS * MAX_ROWS * MAX_HEIGHT * sizeof(int));
    for (int i = 0; i < MAX_COLS; i++) {
      point_cloud[i] = point_cloud[0] + i * MAX_ROWS;
      for (int j = 0; j < MAX_ROWS; j++) {
        point_cloud[i][j] = point_cloud[0][0] + MAX_HEIGHT * (i * MAX_ROWS + j);
      }
    }
    origin_x = MAX_COLS / 2;
    origin_y = MAX_ROWS / 2;
    origin_z = MAX_HEIGHT / 2;
  } else {
    perror("unable to get the window size.\n");
  }
  write(STDOUT_FILENO, "\x1b[1;1H", sizeof("\x1b[1;1H"));
}

void draw_torus() {
  calculate_torus_coordinates();
  // print_point_cloud();

  render_to_screen_canvas(50, 80);
  print_canvas();

  // for (int focus = 25; focus <= 150; focus += 5) {
  //   render_to_screen_canvas(focus, focus * 2);
  //   print_canvas();
  //   sleep(1);
  //   clear_screen();
  // }
}

int main(int argc, char *argv[]) {
  enable_raw_mode();
  clear_screen();
  initialize_point_cloud();
  draw_torus();
  char c;
  while (read(STDIN_FILENO, &c, 1) > 0) {
    if (c == 'q') {
      quit_program(0);
    }
    //  TODO: add keyboard controls
  }
  return 0;
}
