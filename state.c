#define _GNU_SOURCE
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "snake_utils.h"
#include "state.h"


#define BOARD_ROWS 18
#define BOARD_COLS 20
#define BOARD_BUF_SIZE (BOARD_COLS + 1)


/* Helper function definitions */
static void set_board_at(game_state_t* state, unsigned int x, unsigned int y, char ch);
static bool is_tail(char c);
static bool is_head(char c);
static bool is_snake(char c);
static char body_to_tail(char c);
static char head_to_body(char c);
static unsigned int get_next_x(unsigned int cur_x, char c);
static unsigned int get_next_y(unsigned int cur_y, char c);
static void find_head(game_state_t* state, unsigned int snum);
static char next_square(game_state_t* state, unsigned int snum);
static void update_tail(game_state_t* state, unsigned int snum);
static void update_head(game_state_t* state, unsigned int snum);


/* Task 1 */
game_state_t* create_default_state() {
  // TODO: Implement this function.
  char **board = malloc(sizeof(char *) * BOARD_ROWS);
  
  if (!board)
  {
    free(board);
    return NULL;
  }
    return NULL;

  for (int i = 0; i < BOARD_ROWS; i++) {
    board[i] = malloc(BOARD_BUF_SIZE);
    if (!board[i]) {
      for (int j = 0; j < i; j++) {
          free(board[j]);
      }
  
      free(board);
      return NULL;
    }

    for (int j = 0; j <= BOARD_COLS - 1; j++) {
      if ( i == 0 || i == (BOARD_ROWS - 1) || j == 0 || j == (BOARD_COLS - 1)) {
        board[i][j] = '#';
      } else {
        board[i][j] = ' ';
      }
    }
    board[i][BOARD_COLS] = '\0';
  }

  board[2][2] = 'd';
  board[2][3] = '>';
  board[2][4] = 'D';
  board[2][9] = '*';

  game_state_t *state = malloc(sizeof(game_state_t));
  if (!state)
  {
    for (int i = 0; i < BOARD_ROWS; i++)
      free(board[i]);
    free(board);
    return NULL;
  }

  state->num_rows = BOARD_ROWS;
  state->num_snakes = 1;
  state->board = board;

  state->snakes = malloc(sizeof(snake_t) * state->num_snakes);

  if(!state->snakes) {
    for (int i = 0; i < BOARD_ROWS; i++) {
        free(board[i]);
    }
    free(board);
    free(state);
    return NULL;
  }

  // 初始化第一条蛇的数据
  snake_t *snake = &state->snakes[0];
  snake->live = true;
  snake->head_x = 4;
  snake->head_y = 2;
  snake->tail_x = 2;
  snake->tail_y = 2;
  return state;
}


/* Task 2 */
void free_state(game_state_t* state) {
  // TODO: Implement this function.
  if (state == NULL)
    return;

  if (state->board != NULL) {
    for (int i = 0; i < state->num_rows; i++) {
      free(state->board[i]);
    }
  }
  free(state->board);
  free(state->snakes);
  free(state);
}

/* Task 3 */
void print_board(game_state_t* state, FILE* fp) {
  // TODO: Implement this function.
  if (state == NULL || fp == NULL) {
    return;
  }
  for (unsigned int i = 0; i < state->num_rows; i++) {
    fprintf(fp, "%s\n", state->board[i]);
  }
}

/*
  Saves the current state into filename. Does not modify the state object.
  (already implemented for you).
*/
void save_board(game_state_t* state, char* filename) {
  FILE* f = fopen(filename, "w");
  print_board(state, f);
  fclose(f);
}


/* Task 4.1 */

/*
  Helper function to get a character from the board
  (already implemented for you).
*/
char get_board_at(game_state_t* state, unsigned int x, unsigned int y) {
  return state->board[y][x];
}

/*
  Helper function to set a character on the board
  (already implemented for you).
*/
static void set_board_at(game_state_t* state, unsigned int x, unsigned int y, char ch) {
  state->board[y][x] = ch;
}

/*
  Returns true if c is part of the snake's tail.
  The snake consists of these characters: "wasd"
  Returns false otherwise.
*/
static bool is_tail(char c) {
  // TODO: Implement this function.
  if (c == 'w' || c == 'a' || c == 's' || c == 'd') {
    return true;
  }
  return false;
}

/*
  Returns true if c is part of the snake's head.
  The snake consists of these characters: "WASDx"
  Returns false otherwise.
*/
static bool is_head(char c) {
  // TODO: Implement this function.
  if (c == 'W' || c == 'A' || c == 'S' || c == 'D' || c == 'x') {
    return true;
  } 
  return false;
}

/*
  Returns true if c is part of the snake.
  The snake consists of these characters: "wasd^<>vWASDx"
*/
static bool is_snake(char c) {
  // TODO: Implement this function.
  if (is_head(c) || is_tail(c) || c == '^' || c == '<' || c == '>' || c == 'v') {
    return true;
  }
  return false;
}

/*
  Converts a character in the snake's body ("^<>v")
  to the matching character representing the snake's
  tail ("wasd").
*/
static char body_to_tail(char c) {
  // TODO: Implement this function.
  switch(c)
  {
    case '^': 
      return 'w';
    case '<':
      return 'a';
    case 'v':
      return 's';
    case '>':
      return 'd';
    default:
      return '?';
  }
}

/*
  Converts a character in the snake's head ("WASD")
  to the matching character representing the snake's
  body ("^<>v").
*/
static char head_to_body(char c) {
  // TODO: Implement this function.
  switch(c)
  {
    case 'W':
      return '^';
    case 'A':
      return '<';
    case 'S':
      return 'v';
    case 'D':
      return '>';
    case 'x':
      return 'x';
    default:
      return '?';
  }
}

/*
  Returns cur_x + 1 if c is '>' or 'd' or 'D'.
  Returns cur_x - 1 if c is '<' or 'a' or 'A'.
  Returns cur_x otherwise.
*/
static unsigned int get_next_x(unsigned int cur_x, char c) {
  // TODO: Implement this function.
  if (c == '>' || c == 'd' || c == 'D') {
    cur_x += 1;
  }
  if (c == '<' || c == 'a' || c == 'A') {
    cur_x -= 1;
  }
  return cur_x;
}

/*
  Returns cur_y + 1 if c is '^' or 'w' or 'W'.
  Returns cur_y - 1 if c is 'v' or 's' or 'S'.
  Returns cur_y otherwise.
*/
static unsigned int get_next_y(unsigned int cur_y, char c) {
  // TODO: Implement this function.
  if (c == '^' || c == 'w' || c =='W') {
    cur_y -= 1;
  }
  if (c == 'v' || c == 's' || c == 'S') {
    cur_y += 1;
  }
  return cur_y;
}

/*
  Task 4.2

  Helper function for update_state. Return the character in the cell the snake is moving into.

  This function should not modify anything.
*/
static char next_square(game_state_t* state, unsigned int snum) {
  // TODO: Implement this function
  snake_t *snake = &state->snakes[snum];
  char head_position_char = get_board_at(state, snake->head_x, snake->head_y);
  unsigned int next_x = get_next_x(snake->head_x, head_position_char);
  unsigned int next_y = get_next_y(snake->head_y, head_position_char);
  
  return get_board_at(state, next_x, next_y);
}


/*
  Task 4.3

  Helper function for update_state. Update the head...

  ...on the board: add a character where the snake is moving

  ...in the snake struct: update the x and y coordinates of the head

  Note that this function ignores food, walls, and snake bodies when moving the head.
*/
static void update_head(game_state_t* state, unsigned int snum) {
  // TODO: Implement this function.
  snake_t *snake = &state->snakes[snum];
  char head_position_char = get_board_at(state, snake->head_x, snake->head_y);
  unsigned int new_x = get_next_x(snake->head_x, head_position_char);
  unsigned int new_y = get_next_y(snake->head_y, head_position_char);

  set_board_at(state, snake->head_x, snake->head_y, head_to_body(head_position_char));

  set_board_at(state, new_x, new_y, head_position_char);

  snake->head_x = new_x;
  snake->head_y = new_y;

}


/*
  Task 4.4

  Helper function for update_state. Update the tail...

  ...on the board: blank out the current tail, and change the new
  tail from a body character (^v<>) into a tail character (wasd)

  ...in the snake struct: update the x and y coordinates of the tail
*/
static void update_tail(game_state_t* state, unsigned int snum) {
  // TODO: Implement this function.
  snake_t * snake = &state->snakes[snum];
  char tail_position_char = get_board_at(state, snake->tail_x, snake->tail_y);
  unsigned int tail_x = snake->tail_x;
  unsigned int tail_y = snake->tail_y;

  set_board_at(state, tail_x, tail_y , ' ');

  unsigned int new_tail_x = tail_x; // 初始
  unsigned int new_tail_y = tail_y;

  switch (tail_position_char) {
    case 'w':
      new_tail_y = tail_y - 1;
      break;
    case 's':
    new_tail_y = tail_y + 1;
      break;
    case 'a':
      new_tail_x = tail_x - 1;
      break;
    case 'd':
      new_tail_x = tail_x + 1;
      break;
    default:
      break;
  }

  char new_body_position_char = get_board_at(state, new_tail_x, new_tail_y);

  char new_tail_char = body_to_tail(new_body_position_char);
  set_board_at(state, new_tail_x, new_tail_y, new_tail_char); // 尾巴更新

  snake->tail_x = new_tail_x;
  snake->tail_y = new_tail_y;

}


/* Task 4.5 */
void update_state(game_state_t* state, int (*add_food)(game_state_t* state)) {
  // TODO: Implement this function.
  for (unsigned int snum = 0; snum < state->num_snakes; snum++) {
    snake_t *snake = &state->snakes[snum];
    if (!snake->live) continue;

    char next_char = next_square(state, snum);

    if (next_char == '#') {
      snake->live = false;
      set_board_at(state, snake->head_x, snake->head_y, 'x');
      continue;
    }

    if (next_char == '*') {
      update_head(state, snum);
      add_food(state);
    } else if (is_snake(next_char)) {
      snake->live = false;
      set_board_at(state, snake->head_x, snake->head_y, 'x');
    } else {
      update_head(state, snum);
      update_tail(state, snum);
    }
  }
  
}


/* Task 5 */
game_state_t* load_board(char* filename) {
  // TODO: Implement this function.
  FILE *f = fopen(filename, "r");
  if (!f) 
    return NULL;

  char **lines = NULL;

  unsigned int num_rows = 0;
  unsigned int num_cols = 0;

  char *line = NULL;
  size_t len = 0;
  ssize_t read;

  while ((read = getline(&line, &len, f)) != -1) {
    if (line[read - 1] == '\n') {
      line[read - 1] = '\0';
    }
   
    num_cols = (unsigned int)strlen(line);
  
    lines = realloc(lines, (num_rows + 1) * sizeof(char *));
    lines[num_rows] = malloc((num_cols + 1) * sizeof(char));
    strcpy(lines[num_rows], line);
    num_rows++;
  }
  free(line);
  fclose(f);

  game_state_t *state = malloc(sizeof(game_state_t));
  state->num_rows = num_rows;
  state->snakes = 0;
  state->board = malloc(num_rows * sizeof(char *));
  for (unsigned int i = 0; i < num_rows; i++){
     num_cols = (unsigned int )strlen(lines[i]);
     state->board[i] = malloc((num_cols + 1) * sizeof(char));
     strcpy(state->board[i],lines[i]);
     free(lines[i]);
  }
  free(lines);
  state->snakes = NULL;
  return state;

}


/*
  Task 6.1

  Helper function for initialize_snakes.
  Given a snake struct with the tail coordinates filled in,
  trace through the board to find the head coordinates, and
  fill in the head coordinates in the struct.
*/
static void find_head(game_state_t* state, unsigned int snum) {
  // TODO: Implement this function.
  snake_t * snake = &state->snakes[snum];
  unsigned int x = snake->tail_x;
  unsigned int y = snake->tail_y;

  char c = get_board_at(state, x, y);

  while(!is_head(c)) {
    unsigned int next_x = get_next_x(x, c);
    unsigned int next_y = get_next_y(y, c);
    x = next_x;
    y = next_y;
    c = get_board_at(state, x, y);
  }

    snake->head_x = x;
    snake->head_y = y;
}


/* Task 6.2 */
game_state_t* initialize_snakes(game_state_t* state) {
  // TODO: Implement this function.
  if (state == NULL || state->board == NULL)
    return state;
  // unsigned int num_cols = (unsigned int)strlen(state->board[0]);
  // printf("%d",num_cols);
  unsigned int snake_num = 0;

  for (unsigned int i = 0; i < state->num_rows; i++){
     unsigned int  num_cols = (unsigned int)strlen(state->board[i]);
    for (unsigned int j = 0; j < num_cols; j ++) {
      if (is_tail(state->board[i][j])) {
        snake_num++;
      }
    }
  }
  if (snake_num == 0) {
    state->snakes = NULL;
    state->num_snakes = 0;
    return state;
  }


  state->snakes = malloc(snake_num * sizeof(snake_t));
  state->num_snakes = snake_num;

  int count = 0;

  for (unsigned int i = 0; i < state->num_rows; i++){
    unsigned int num_cols = (unsigned int)strlen(state->board[i]);
    for (unsigned int j = 0; j < num_cols; j++)
    {
      if (is_tail(state->board[i][j]))
      {
        snake_t *snake = &state->snakes[count];
        snake->tail_x = j;
        snake->tail_y = i;
        snake->live = true;
        count++;
      }
    }
  }
   
  for (unsigned int i = 0; i < state->num_snakes; i++) {
    find_head(state, i);
  }
  return state;
}
