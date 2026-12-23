#!/usr/bin/perl
# limit.pl <seconds> <command …>: runs the command in a process group of its own and kills the whole
# group once the time is up (exit 124), so a hung test never outlives its run. It first waits for one of
# the machine's $VELVET_SLOTS (3) places, which all worktrees share, in the order they came; the wait
# doesn't count as time. With VELVET_FIRST=1 it goes before all who wait: for the integrator's full check.
use strict; use warnings; use Fcntl ':flock'; use Time::HiRes 'time';
my $s = shift; my $slot = slot();
my $pid = fork // die;
if (!$pid) { setpgrp; exec @ARGV or die "limit: $ARGV[0]: $!" }
$SIG{ALRM} = sub { print STDERR "limit: killed after ${s}s: @ARGV\n"; kill 'KILL', -$pid; waitpid $pid, 0; exit 124 };
$SIG{INT} = $SIG{TERM} = sub { kill 'KILL', -$pid; exit 130 };
alarm $s; waitpid $pid, 0; exit($? & 127 ? 128 + ($? & 127) : $? >> 8);

# A lock ends with this process, however it ends; the command doesn't inherit it.
sub slot {
  my $dir = "$ENV{HOME}/.cache/velvet-slots"; system 'mkdir', '-p', $dir;
  # Only the first in the queue looks for a place, or whoever came last could be the one who gets it.
  my $me = sprintf '%017.6f-%d', $ENV{VELVET_FIRST} ? 1 : time, $$; my $line = "$dir/queue"; mkdir $line;
  open my $ticket, '>', "$line/$me" or die "limit: $line/$me: $!"; flock $ticket, LOCK_EX;
  while (1) {
    if (!first($line, $me)) { select undef, undef, undef, 0.2; next }
    for my $i (1 .. ($ENV{VELVET_SLOTS} // 3)) {
      open my $f, '>', "$dir/$i" or die "limit: $dir/$i: $!";
      if (flock $f, LOCK_EX | LOCK_NB) { unlink "$line/$me"; return $f }
    }
    select undef, undef, undef, 0.2;
  }
}
# Nobody alive came before `$me`. A ticket that isn't locked is of one who was killed.
sub first {
  my ($line, $me) = @_; opendir my $d, $line or return 1;
  for my $other (sort grep { /^\d/ } readdir $d) {
    return 1 if $other ge $me;
    open my $f, '<', "$line/$other" or next;
    return 0 unless flock $f, LOCK_EX | LOCK_NB;
    unlink "$line/$other";
  }
  return 1;
}
