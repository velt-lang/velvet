#!/usr/bin/perl
# limit.pl <seconds> <command …>: runs the command in a process group of its own and kills the whole
# group once the time is up (exit 124), so a hung test never outlives its run. It first waits for one of
# the machine's $VELVET_SLOTS (3) places, which all worktrees share; the wait doesn't count as time.
use strict; use warnings; use Fcntl ':flock';
my $s = shift; my $slot = slot();
my $pid = fork // die;
if (!$pid) { setpgrp; exec @ARGV or die "limit: $ARGV[0]: $!" }
$SIG{ALRM} = sub { print STDERR "limit: killed after ${s}s: @ARGV\n"; kill 'KILL', -$pid; waitpid $pid, 0; exit 124 };
$SIG{INT} = $SIG{TERM} = sub { kill 'KILL', -$pid; exit 130 };
alarm $s; waitpid $pid, 0; exit($? & 127 ? 128 + ($? & 127) : $? >> 8);

# A lock ends with this process, however it ends; the command doesn't inherit it.
sub slot {
  my $dir = "$ENV{HOME}/.cache/velvet-slots"; system 'mkdir', '-p', $dir;
  while (1) {
    for my $i (1 .. ($ENV{VELVET_SLOTS} // 3)) {
      open my $f, '>', "$dir/$i" or die "limit: $dir/$i: $!";
      return $f if flock $f, LOCK_EX | LOCK_NB;
    }
    select undef, undef, undef, 0.2;
  }
}
