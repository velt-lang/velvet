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
for my $file (sort(glob('packages/*/package.velt apps/*/package.velt apps/*/*/package.velt examples/*/package.velt')), 'velt.lock.json') {
  next unless -e $file;
  my $n = 0;
  for my $line (split /\n/, text($file)) {
    $n++;
    # (In a manifest the commit stands on a line of its own; in the lock file in the address, asked for and found.)
    my @named = $file eq 'velt.lock.json' ? ($line =~ /\Q$from\E/ ? $line =~ /[=#]([0-9a-f]{40})\b/g : ()) : $line =~ /\brev: "([^"]*)"/g;
    for my $rev (@named) {
      $seen++;
      next if $rev eq $commit;
      $bad++;
      print "$file:$n: names $rev, and the compiler is $commit (scripts/framework-toolchain.sh)\n";
    }
  }
}
print "velt-rev: $seen places name Velt's commit, $bad another one than the compiler's\n";
exit($bad ? 1 : 0);
