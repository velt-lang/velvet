#!/usr/bin/env perl
# scripts/breaks.pl [folder …]: looks through the mutations.txt of these packages, or of all, and names each line that can't be tried:
# with too many parts or too few, or whose text isn't in the file. What a line is: scripts/mutate.sh.
# --parts: takes one line, on its input, apart for mutate.sh: file, text, replacement and test file, each ended by a NUL. When it
# can't be, the first is empty and the second says why.
use strict; use warnings;
use File::Basename 'dirname';

# The parts of a line without its "@mac ", or why it has none.
sub parts {
  my ($line) = @_;
  my $test = '';
  if ($line =~ m{ \| *((?:packages|apps)/[^/| ]+/tests/[^| ]+\.velt)$} && -f $1) {
    $test = $1;
    $line = substr $line, 0, -length $test;
    $line =~ s/ \| $//;
  }
  $line =~ s/ \|$//; # (nothing after it: an empty replacement)
  my @p = split / \| /, $line, -1;
  return (undef, 'it has no text to be replaced') if @p < 2 || $p[1] eq '';
  return (undef, 'it has ' . @p . ' parts besides the test: write " \| " for a " | " that belongs to the code, and look whether that test is there') if @p > 3;
  push @p, '' if @p < 3;
  s/ \\\|(?= )/ |/g for @p[1, 2];
  return (@p, $test);
}

if (@ARGV && $ARGV[0] eq '--parts') {
  my $line = <STDIN>; chomp $line;
  my @p = parts($line);
  print map { ($_ // '') . "\0" } defined $p[0] ? @p : ('', $p[1], '', '');
  exit;
}
chdir dirname($0) . '/..' or die;
my @lists = map { s{/$}{}r . '/mutations.txt' } @ARGV ? @ARGV : glob 'packages/* apps/*';
my ($bad, %code) = (0);
for my $list (@lists) {
  open my $f, '<', $list or next;
  while (my $line = <$f>) {
    next if $line =~ /^#|^\s*$/;
    chomp $line; $line =~ s/^\@\w+ //;
    my ($file, $text) = parts($line);
    my $why = $text;
    if (defined $file) {
      $code{$file} //= do { local $/; open my $c, '<', $file; $c ? <$c> : '' };
      $why = index($code{$file}, $text) < 0 ? "there is no \"$text\" in $file" : '';
    }
    if ($why ne '') { print "$list:$.: $why\n"; $bad = 1 }
  }
}
exit $bad;
