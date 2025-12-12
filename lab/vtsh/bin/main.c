#include <stdio.h>
#include <unistd.h>
#include <vtsh.h>
#include <vtsh_utils.h>

int main() {
  vtsh_setup_signal_handlers();
  vtsh_setup_terminal();
  (void)setvbuf(stdin, NULL, _IONBF, 0);
  print_prompt();
  vtsh_loop();
  vtsh_restore_terminal();
  return 0;
}
