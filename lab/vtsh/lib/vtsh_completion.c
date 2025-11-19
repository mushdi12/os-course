#include "vtsh_completion.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "vtsh_common.h"
#include "vtsh_utils.h"

#define MAX_COMPLETIONS 256
#define MAX_PATH_LENGTH 4096


typedef struct {
  char** matches;
  size_t count;
} CompletionMatches;

static void free_completions(CompletionMatches* comp) {
  if (comp->matches) {
    for (size_t i = 0; i < comp->count; i++) {
      free(comp->matches[i]);
    }
    free((void *)comp->matches);
    comp->matches = NULL;
    comp->count = 0;
  }
}

static int is_executable(const char* path) {
  return access(path, X_OK) == 0;
}

static int is_duplicate_match(const char* match, const CompletionMatches* comp) {
  for (size_t i = 0; i < comp->count; i++) {
    if (strcmp(comp->matches[i], match) == 0) {
      return 1;
    }
  }
  return 0;
}

static int add_completion_match(const char* match, CompletionMatches* comp) {
  if (comp->count >= MAX_COMPLETIONS || is_duplicate_match(match, comp)) {
    return 0;
  }

  char** new_matches = (char **)realloc((void *)comp->matches,
                                        (comp->count + 1) * sizeof(char*));
  if (!new_matches) {
    return 0;
  }

  comp->matches = new_matches;
  comp->matches[comp->count] = strdup(match);
  if (!comp->matches[comp->count]) {
    return 0;
  }

  comp->count++;
  return 1;
}


static void process_path_entry(const char* entry_name, const char* dir_path,
                               CompletionMatches* comp, const char* prefix) {
  if (strncmp(entry_name, prefix, strlen(prefix)) != 0) {
    return;
  }

  if (is_duplicate_match(entry_name, comp)) {
    return;
  }

  char full_path[MAX_PATH_LENGTH];
  (void)snprintf(full_path, sizeof(full_path), "%s/%s", dir_path, entry_name);
  if (is_executable(full_path)) {
    (void)add_completion_match(entry_name, comp);
  }
}


static void process_path_directory(const char* dir_path, const char* prefix,
                                   CompletionMatches* comp) {
  if (comp->count >= MAX_COMPLETIONS) {
    return;
  }

  DIR* dir = opendir(dir_path);
  if (!dir) {
    return;
  }

  struct dirent* entry = NULL;
  // NOLINTNEXTLINE
  while ((entry = readdir(dir)) != NULL && comp->count < MAX_COMPLETIONS) {
    process_path_entry(entry->d_name, dir_path, comp, prefix);
  }

  closedir(dir);
}


static void find_commands_in_path(const char* prefix, CompletionMatches* comp) {
  // NOLINTNEXTLINE
  const char* path_env = getenv("PATH");
  if (!path_env) {
    return;
  }

  char* path_copy = strdup(path_env);
  if (!path_copy) {
    return;
  }

  // NOLINTNEXTLINE
  char* path_token = strtok(path_copy, ":");
  while (path_token && comp->count < MAX_COMPLETIONS) {
    process_path_directory(path_token, prefix, comp);
    // NOLINTNEXTLINE
    path_token = strtok(NULL, ":");
  }

  free(path_copy);
}


static void process_file_entry(const char* entry_name, const char* prefix,
                               CompletionMatches* comp) {
  if (strncmp(entry_name, prefix, strlen(prefix)) != 0) {
    return;
  }

  
  if (prefix[0] != '.' && entry_name[0] == '.') {
    return;
  }

  add_completion_match(entry_name, comp);
}


static void find_files_in_current_dir(const char* prefix,
                                      CompletionMatches* comp) {
  char* cwd = getcwd(NULL, 0);
  if (!cwd) {
    return;
  }

  DIR* dir = opendir(cwd);
  if (!dir) {
    free(cwd);
    return;
  }

  struct dirent* entry = NULL;
  // NOLINTNEXTLINE
  while ((entry = readdir(dir)) != NULL && comp->count < MAX_COMPLETIONS) {
    process_file_entry(entry->d_name, prefix, comp);
  }

  closedir(dir);
  free(cwd);
}


static char* find_common_prefix(CompletionMatches* comp) {
  if (comp->count == 0) {
    return NULL;
  }
  if (comp->count == 1) {
    return strdup(comp->matches[0]);
  }

  size_t min_len = strlen(comp->matches[0]);
  for (size_t i = 1; i < comp->count; i++) {
    size_t len = strlen(comp->matches[i]);
    if (len < min_len) {
      min_len = len;
    }
  }

  size_t common_len = 0;
  for (size_t i = 0; i < min_len; i++) {
    char current_char = comp->matches[0][i];
    int all_match = 1;
    for (size_t j = 1; j < comp->count; j++) {
      if (comp->matches[j][i] != current_char) {
        all_match = 0;
        break;
      }
    }
    if (!all_match) {
      break;
    }
    common_len++;
  }

  char* prefix = malloc(common_len + 1);
  if (prefix) {
    strncpy(prefix, comp->matches[0], common_len);
    prefix[common_len] = '\0';
  }
  return prefix;
}


static void print_completions(CompletionMatches* comp) {
  if (comp->count == 0) {
    return;
  }

  (void)printf("\n");
  for (size_t i = 0; i < comp->count; i++) {
    (void)printf("%s  ", comp->matches[i]);
  }
  (void)printf("\n");
  (void)fflush(stdout);
}

int vtsh_complete(char* line, size_t* pos) {
  if (!line || !pos || *pos == 0) {
    return 0;
  }

  
  size_t word_start = *pos;
  while (word_start > 0 && line[word_start - 1] != ' ') {
    word_start--;
  }

 
  size_t prefix_len = *pos - word_start;
  if (prefix_len == 0) {
    return 0;
  }

  char* prefix = malloc(prefix_len + 1);
  if (!prefix) {
    return 0;
  }
  strncpy(prefix, line + word_start, prefix_len);
  prefix[prefix_len] = '\0';

  CompletionMatches comp = {NULL, 0};

  int is_first_word = (word_start == 0);
  if (is_first_word) {
    find_commands_in_path(prefix, &comp);
  }


  find_files_in_current_dir(prefix, &comp);

  int result = (int)comp.count;

  if (comp.count == 0) {
    
    (void)printf("\a");
    (void)fflush(stdout);
  } else if (comp.count == 1) {
    
    char* match = comp.matches[0];
    size_t match_len = strlen(match);
    size_t suffix_len = match_len - prefix_len;

    if (*pos + suffix_len < MAX_LINE_LENGTH - 1) {
      
      memmove(line + *pos + suffix_len, line + *pos,
              strlen(line + *pos) + 1);
      
      memcpy(line + *pos, match + prefix_len, suffix_len);
      *pos += suffix_len;
      
      (void)printf("%s", match + prefix_len);
      (void)fflush(stdout);
    }
  } else {
    
    print_completions(&comp);
    
    print_prompt();
    (void)printf("%s", line);
    (void)fflush(stdout);
  }

  free_completions(&comp);
  free(prefix);
  return result;
}

