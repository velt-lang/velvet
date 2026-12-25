// platform (internal): processes that the C tests beside this start and end. Never a plain `kill` with what `fork` gave: when it
// fails that is -1, and `kill(-1, …)` ends every program of the user.
#pragma once
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <unistd.h>

// As `fork`. When it fails the test ends, and says so.
static pid_t forked(void) {
  pid_t child = fork();
  if (child < 0) perror("fork"), exit(1);
  return child;
}
// Nobody, and never a group, for a number that is no process'.
static void send_to(pid_t one, int signal) {
  if (one > 0) kill(one, signal);
}
