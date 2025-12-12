#include "vtsh.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "vtsh_common.h"
#include "vtsh_completion.h"
#include "vtsh_executor.h"
#include "vtsh_parser.h"
#include "vtsh_utils.h"

static int is_exit_command(const char* trimmed) {
  return strncmp(trimmed, "exit", 4) == 0 &&
         (trimmed[4] == '\0' || trimmed[4] == '\n');
}

static void process_command_line(const char* trimmed) {
  CommandList* cmd_list = vtsh_parse_line(trimmed);
  if (cmd_list == NULL) {
    (void)printf("Syntax error\n");
  } else if (cmd_list->count > 0) {
    vtsh_execute_command(cmd_list);
  }
  if (cmd_list != NULL) {
    vtsh_free_command_list(cmd_list);
  }
}

static int handle_eof(ssize_t bytes_read, char* line, size_t* pos) {
  if (bytes_read == 0) {
    if (*pos == 0) {
      if (is_interactive()) {
        (void)printf("\n");
      }
      return 1;
    }
    *pos = 0;
    line[0] = '\0';
    if (is_interactive()) {
      (void)printf("\n");
    }
    print_prompt();
  }
  return 1;
}

static void handle_tab(char* line, size_t* pos) {
  line[*pos] = '\0';
  vtsh_complete(line, pos);
}

static int handle_ctrl_d(char* line, size_t* pos) {
  if (*pos == 0) {
    if (is_interactive()) {
      (void)printf("\n");
    }
    return 1;
  }
  *pos = 0;
  line[0] = '\0';
  if (is_interactive()) {
    (void)printf("\n");
  }
  print_prompt();
  return 0;
}

static void handle_backspace(char* line, size_t* pos) {
  if (*pos > 0) {
    (*pos)--;
    memmove(line + *pos, line + *pos + 1, strlen(line + *pos + 1) + 1);
    if (is_interactive()) {
      (void)printf("\b \b");
      (void)fflush(stdout);
    }
  }
}

static int handle_newline(char* line, size_t* pos) {
  if (is_interactive()) {
    (void)printf("\n");
  }
  line[*pos] = '\0';
  *pos = 0;

  char* trimmed = trim_whitespace(line);

  if (strlen(trimmed) == 0) {
    print_prompt();
    return 0;
  }

  if (is_exit_command(trimmed)) {
    return 1;
  }

  process_command_line(trimmed);
  print_prompt();
  return 0;
}

static void handle_regular_char(char chr, char* line, size_t* pos) {
  if (*pos < MAX_LINE_LENGTH - 1) {
    line[(*pos)++] = chr;
    line[*pos] = '\0';
    if (is_interactive()) {
      (void)printf("%c", (unsigned char)chr);
      (void)fflush(stdout);
    }
  }
}

void vtsh_loop() {
  char line[MAX_LINE_LENGTH];
  size_t pos = 0;

  while (1) {
    char chr = '\0';
    ssize_t bytes_read = read(STDIN_FILENO, &chr, 1);

    if (bytes_read <= 0) {
      if (handle_eof(bytes_read, line, &pos)) {
        break;
      }
      continue;
    }

    if (chr == '\t') {
      handle_tab(line, &pos);
    } else if (chr == '\004') {
      if (handle_ctrl_d(line, &pos)) {
        break;
      }
    } else if (chr == '\b' || chr == '\177') {
      handle_backspace(line, &pos);
    } else if (chr == '\n' || pos >= MAX_LINE_LENGTH - 1) {
      if (handle_newline(line, &pos)) {
        break;
      }
    } else {
      handle_regular_char(chr, line, &pos);
    }
  }
}
