#!/usr/bin/env perl
# scripts/new-folder.pl [file …]: a script that gets no folder of its own from mktemp ends there. Else the variable is empty, and a later rm -rf "$work/run" deletes
# /run. So every call of mktemp is one of these:
#   work=$(mktemp -d) || exit 1          in any script; `return`, or a block whose last command is one of these, may stand there too, and the script's own `stop` or `die`
#   work=$(mktemp -d)                    where the script has `set -e` by then
# and never inside something else: in $(cd "$(mktemp -d)" && pwd) a failure is lost, also with set -e, as `cd ""` stays where it is: then the folder that is deleted
# at the end is the one that the script was started in. `export` and `local` before it lose it too.
# Says where one is otherwise; all scripts that Git knows when no file is named. (Its own test has such lines on purpose.)
use strict; use warnings;
use File::Basename 'dirname';
if (!@ARGV) {
  chdir dirname($0) . '/..' or die "new-folder: no repository\n";
  @ARGV = grep { $_ ne 'scripts/new-folder-test.sh' } split /\n/, `git ls-files -- '*.sh' 'scripts/hooks/*'`;
  @ARGV or die "new-folder: Git knows no script here\n";
}
my $bad = 0;
# What stands before the assignment: nothing, or the end of another command.
my $begins = qr/(?:^|[;{(]|&&|\|\||\bthen|\belse|\bdo)\s*/;
my $call = qr/\$\(\s*mktemp\b[^()`]*\)/;
for my $file (@ARGV) {
  open my $in, '<', $file or die "new-folder: can't read $file: $!\n";
  my $all = do { local $/; <$in> }; seek $in, 0, 0; $. = 0;
  # What ends a script: these, and a function of that name that it has itself. A block that only warns doesn't.
  my $end = join '|', 'exit', 'return', grep { $all =~ /^\s*(?:function\s+)?$_\s*\(\)/m } 'stop', 'die';
  my $stops = qr/(?:(?:$end)\b|\{(?:\$\{[^}]*\}|[^}])*[;{]\s*(?:$end)\b[^;}|&]*;\s*\})/;
  my $ends = 0;
  while (my $line = <$in>) {
    next if $line =~ /^\s*#/;
    $ends = 1 if $line =~ /^\s*set\s+-[a-z]*e/; $ends = 0 if $line =~ /^\s*set\s+\+[a-z]*e/;
    my $calls = () = $line =~ /(?:\$\(|`|(?:^|[;&|]|\bthen|\bdo)\s*)\s*mktemp\b/g or next;
    my $ended = () = $line =~ /$begins(?:\w+=(?:"[^"]*"|[^\s"'\$;]*|\$\w+) +)*\w+=$call(?:\s*&&[^|;]*)?\s*\|\|\s*$stops/g;
    my $plain = $ends ? () = $line =~ /$begins(?:\w+=\S* +)*\w+=$call\s*(?:;|$)/g : 0;
    next if $ended + $plain >= $calls;
    print "$file:$.: a mktemp that fails doesn't end the script: $line"; $bad = 1;
  }
}
exit $bad;
