#!/usr/bin/perl
# silent.pl <log of `velt test`>: the log, with a line "FAILED <file> (build failed)" after each program of which nothing is
# told: neither a test that passed, nor one that failed or was left out. Exit 1 if there was one. When a program that only
# names the files of its tests, without a test or an import of velt/test in it, doesn't build, the compiler we pin says
# "test result: ok. 0 passed" and ends as if all were well; velt 33a22e1a says it as here.
use strict; use warnings;
my ($file, $silent);
sub over { if (defined $file) { print "FAILED $file (build failed)\n"; $silent = 1 } undef $file }
while (<>) {
  s/\r$//;
  if (/^running (\S.*)$/) { my $next = $1; over(); $file = $next }
  elsif (/^(ok|FAILED|skipped|did nothing)\b/) { undef $file }
  elsif (/^test result: /) { over() }
  print;
}
over();
exit($silent ? 1 : 0);
