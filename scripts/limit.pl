#!/usr/bin/perl
# limit.pl <seconds> <command …>: runs the command in a process group of its own and kills the whole
# group once the time is up (exit 124), so a hung test never outlives its run.
use strict; use warnings;
my $s = shift; my $pid = fork // die;
if (!$pid) { setpgrp; exec @ARGV or die "limit: $ARGV[0]: $!" }
$SIG{ALRM} = sub { print STDERR "limit: killed after ${s}s: @ARGV\n"; kill 'KILL', -$pid; waitpid $pid, 0; exit 124 };
$SIG{INT} = $SIG{TERM} = sub { kill 'KILL', -$pid; exit 130 };
alarm $s; waitpid $pid, 0; exit($? & 127 ? 128 + ($? & 127) : $? >> 8);
