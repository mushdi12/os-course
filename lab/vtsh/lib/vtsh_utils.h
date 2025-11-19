#pragma once

const char* vtsh_prompt(void);

char* trim_whitespace(char* str);

void print_prompt(void);

int is_interactive(void);

void vtsh_setup_terminal(void);

void vtsh_restore_terminal(void);
