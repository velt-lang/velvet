#!/usr/bin/env perl
# scripts/outside/guide.pl [page]: the code in docs/extending.md is the code of scripts/outside's packages. A line **`scripts/outside/<file>`** names
# the file of the blocks of code that follow it, up to the next such line or heading: each block must be that file whole, or lines of it that
# follow one another. A block before any such line, or a file that isn't there, is a fault too; a block of `sh`, commands, is left alone. Says what
# differs and ends with 1.
use strict; use warnings;
use File::Basename 'dirname';
my $root = dirname($0) . '/../..';
my $page = @ARGV ? shift : "$root/docs/extending.md";
sub lines { my ($file) = @_; open my $in, '<:raw', $file or return; my @all = map { s/\r?\n$//r } <$in>; \@all }

my $text = lines($page) or die "guide: can't read $page\n";
my ($file, $in, $shell, @block, $at, @faults, $blocks);
# Whether the block stands in the file as lines that follow one another.
sub within {
  my ($block, $all) = @_;
  return 1 if !@$block;
  for my $from (0 .. @$all - @$block) {
    my $same = 1;
    for my $i (0 .. $#$block) { if ($all->[$from + $i] ne $block->[$i]) { $same = 0; last } }
    return 1 if $same;
  }
  0;
}
for my $n (1 .. @$text) {
  my $line = $text->[$n - 1];
  if ($shell) { $shell = 0 if $line =~ /^```\s*$/; next }
  if ($in) {
    if ($line =~ /^```\s*$/) {
      $in = 0; $blocks++;
      if (!defined $file) { push @faults, "line $at: a block of code that names no file of scripts/outside" }
      else {
        my $all = lines("$root/$file");
        if (!$all) { push @faults, "line $at: $file isn't there" }
        elsif (!within(\@block, $all)) { push @faults, "line $at: this block isn't in $file as it stands there" }
      }
    } else { push @block, $line }
  }
  # (Commands for a shell are no file's lines: such a block is left alone.)
  elsif ($line =~ /^```sh\s*$/) { $shell = 1; $at = $n }
  elsif ($line =~ /^```/) { $in = 1; @block = (); $at = $n }
  elsif ($line =~ m{^\*\*`(scripts/outside/[\w./-]+)`\*\*\s*$}) { $file = $1 }
  elsif ($line =~ /^#/) { undef $file }
}
push @faults, "line $at: a block of code that doesn't end" if $in || $shell;
push @faults, "no code in $page" if !$blocks;
if (@faults) { print "guide: $_\n" for @faults; exit 1 }
print "guide: $blocks blocks of code, each as its file has it\n";
