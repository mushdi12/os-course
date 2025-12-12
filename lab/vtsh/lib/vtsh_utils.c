#include "vtsh_utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

int is_interactive(void) {
  return isatty(STDIN_FILENO);
}

const char* vtsh_prompt(void) {
  return "vtsh> ";
}

char* trim_whitespace(char* str) {
  char* end = str + strlen(str) - 1;
  while (end > str && (*end == ' ' || *end == '\t' || *end == '\n')) {
    *end = '\0';
    end--;
  }
  while (*str == ' ' || *str == '\t' || *str == '\n') {
    str++;
  }
  return str;
}

void print_prompt(void) {
  if (is_interactive()) {
    (void)printf("%s", vtsh_prompt());
    (void)fflush(stdout);
  }
}


static struct termios original_termios;  // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

static void restore_terminal_handler(void) {
  // NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
  tcsetattr(STDIN_FILENO, TCSANOW, &original_termios);
}

void vtsh_setup_terminal(void) {
  if (!is_interactive()) {
    return;
  }
  
  // NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
  tcgetattr(STDIN_FILENO, &original_termios);
  
  if (atexit(restore_terminal_handler) != 0) {
    perror("atexit");
    // NOLINTNEXTLINE(concurrency-mt-unsafe) - однопоточная программа, exit() безопасен
    exit(EXIT_FAILURE);
  }
  
  struct termios new_termios = original_termios;
  new_termios.c_lflag &= ~((unsigned int)ICANON | (unsigned int)ECHO);
  new_termios.c_cc[VMIN] = 1;
  new_termios.c_cc[VTIME] = 0;
  
  tcsetattr(STDIN_FILENO, TCSANOW, &new_termios);
}

void vtsh_restore_terminal(void) {
  if (!is_interactive()) {
    return;
  }
  // NOLINTNEXTLINE(cppcoreguidelines-avoid-non-const-global-variables)
  tcsetattr(STDIN_FILENO, TCSANOW, &original_termios);
}
