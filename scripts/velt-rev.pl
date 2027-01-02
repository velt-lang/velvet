#!/usr/bin/env perl
# scripts/velt-rev.pl [folder]: whether every app that takes one of Velt's own packages out of its repository takes it at the commit of the compiler
# (`commit=` in scripts/framework-toolchain.sh): in each package.velt and in velt.lock.json. `folder`: another repository than this one. It builds nothing.
use strict; use warnings;
use File::Basename 'dirname';
my $root = @ARGV ? shift : dirname($0) . '/..';
chdir $root or die "velt-rev: no folder $root\n";
my $from = 'github.com/velt-lang/velt';

sub text { my ($file) = @_; open my $in, '<:raw', $file or die "velt-rev: can't read $file: $!\n"; local $/; <$in> }
my ($commit) = text('scripts/framework-toolchain.sh') =~ /^commit=([0-9a-f]{40})\b/m or die "velt-rev: scripts/framework-toolchain.sh has no line commit=\n";

my ($seen, $bad) = (0, 0);
# A commit that `file` names at the place `at` of its text.
sub named {
  my ($file, $text, $at, $rev) = @_;
  $seen++;
  return if $rev eq $commit;
  $bad++;
  my $line = 1 + (substr($text, 0, $at) =~ tr/\n//);
  print "$file:$line: names $rev, and the compiler is $commit (scripts/framework-toolchain.sh)\n";
}
for my $file (sort(glob('packages/*/package.velt apps/*/package.velt apps/*/*/package.velt examples/*/package.velt scripts/outside/*/package.velt'))) {
  my $text = text($file);
  # (An entry of its own braces: another package from Git has a commit of its own.)
  while ($text =~ /\{([^{}]*)\}/g) {
    my ($entry, $from_at) = ($1, $-[1]);
    next unless $entry =~ /\bgit: "[^"]*\Q$from\E[".\/]/;
    named($file, $text, $from_at + $-[1], $1) while $entry =~ /\brev: "([^"]*)"/g;
  }
}
if (-e 'velt.lock.json') {
  my $text = text('velt.lock.json');
  # (In the address, as it was asked for and as it was found.)
  while ($text =~ /"[^"\n]*\Q$from\E[^"\n]*"/g) {
    my ($address, $from_at) = ($&, $-[0]);
    named('velt.lock.json', $text, $from_at + $-[1], $1) while $address =~ /[=#]([0-9a-f]{40})\b/g;
  }
}
# (The shop and the shelf do. Nothing found is a form of these files that isn't known here, and would be green for ever.)
if ($seen == 0) { print "velt-rev: no place names Velt's commit: has the form of the manifests changed?\n"; exit 1 }
print "velt-rev: $seen places name Velt's commit, $bad another one than the compiler's\n";
exit($bad ? 1 : 0);
