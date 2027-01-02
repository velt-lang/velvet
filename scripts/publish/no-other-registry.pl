#!/usr/bin/env perl
# scripts/publish/no-other-registry.pl <workspace, or folders and files of it>: whether nothing in them leads a publish elsewhere: no manifest has the word registry, in whatever form it is
# written, outside of a comment that has its line for itself, none has a letter written as a number, and no package.local.velt is there.
use strict; use warnings;
use File::Find 'find';
@ARGV or die "no-other-registry: which folder?\n";
-e or die "no-other-registry: no $_\n" for @ARGV;
my ($bad, $seen) = (0, 0);
find({ no_chdir => 1, wanted => sub {
  my ($name) = m{([^/]+)$};
  if ($name eq 'package.local.velt') { print "$_: a local file leads elsewhere\n"; $bad = 1 }
  return unless $name eq 'package.velt' || $name eq 'velt.workspace.velt';
  $seen++;
  open my $in, '<:raw', $_ or die "no-other-registry: can't read $_: $!\n";
  my $t = do { local $/; <$in> // '' };
  $t =~ s{^\s*//.*$}{}mg;
  if ($t =~ /registry|\\[ux]/i) { print "$_: names a registry, or hides a word\n"; $bad = 1 }
} }, @ARGV);
$seen or die "no-other-registry: no manifest in @ARGV\n";
exit $bad;
