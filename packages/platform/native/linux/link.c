// A link that goes out of the app: xdg-open, which every desktop has, asks the desktop or its portal. The address is one of its
// arguments, and no shell sees it on the way there.
#define _GNU_SOURCE
#include <dirent.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <spawn.h>
#include <stdlib.h>
#include <sys/wait.h>

#include "../link.h"

extern char **environ;

// Until it is done, or it would stay in the system's list of processes as long as the app runs.
static void *wait_for(void *process) {
  waitpid((pid_t)(intptr_t)process, NULL, 0);
  return NULL;
}

// Our files are none of the browser's: those that would go along are closed for it, but for what it says.
static void keep_files(posix_spawn_file_actions_t *files) {
  DIR *all = opendir("/proc/self/fd");
  if (!all) return;
  for (struct dirent *one; (one = readdir(all));) {
    int file = atoi(one->d_name);
    if (file > 2 && file != dirfd(all) && !(fcntl(file, F_GETFD) & FD_CLOEXEC)) posix_spawn_file_actions_addclose(files, file);
  }
  closedir(all);
}

int32_t vui_link_out(const char *url) {
  // In a session of its own, and with the signals as they are by themselves: what ends the app doesn't end the browser.
  posix_spawnattr_t how;
  posix_spawn_file_actions_t files;
  sigset_t none, all;
  sigemptyset(&none);
  sigfillset(&all);
  posix_spawnattr_init(&how);
  posix_spawnattr_setflags(&how, POSIX_SPAWN_SETSID | POSIX_SPAWN_SETSIGMASK | POSIX_SPAWN_SETSIGDEF);
  posix_spawnattr_setsigmask(&how, &none);
  posix_spawnattr_setsigdefault(&how, &all);
  posix_spawn_file_actions_init(&files);
  keep_files(&files);
  char *const words[] = {"xdg-open", (char *)url, NULL};
  pid_t process;
  int failed = posix_spawnp(&process, "xdg-open", &files, &how, words, environ);
  posix_spawn_file_actions_destroy(&files);
  posix_spawnattr_destroy(&how);
  if (failed) return 0;
  pthread_t waits;
  if (!pthread_create(&waits, NULL, wait_for, (void *)(intptr_t)process)) pthread_detach(waits);
  return 1;
}
