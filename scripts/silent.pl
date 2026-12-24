#!/usr/bin/perl
# silent.pl <log of `velt test`>: the log, with a line "FAILED <file> (build failed)" after each program that didn't build and
# of which nothing is told. Exit 1 if there was one. When a program that only names the files of its tests, without a test or
# an import of velt/test in it, doesn't build, the compiler we pin says "test result: ok. 0 passed" and ends as if all were
# well; velt 33a22e1a says it as here. One that has no test for this system tells nothing either, and is no failure: it ran,
# and the line that names it says so, or the compiler had no error.
use strict; use warnings;
my ($file, $error, $begun, $silent);
sub over { if (defined $file && $error) { print "FAILED $file (build failed)\n"; $silent = 1 } undef $file }
while (<>) {
  s/\r$//;
  # All is built before the first one runs, so what a test prints isn't taken for the compiler's.
  $error = 1 if !$begun && /^(\S.*: )?error(\[[^]]*\])?: /;
  if (/^running (\S.*)$/) { my $next = $1; over(); $begun = 1; $file = $next =~ /\.velt$/ ? $next : undef }
  elsif (/^(ok|FAILED|skipped|did nothing)\b/) { undef $file }
  elsif (/^test result: /) { over() }
  print;
}
over();
exit($silent ? 1 : 0);
