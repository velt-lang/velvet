#!/usr/bin/env perl
# scripts/small-doors.pl [--all]: the small modules of velvet/native stay small: none of those named below takes in, by what it imports and what that
# imports, the stage, the scene or the graphics card. A program that only keeps settings would hold them all then, and in a page ask for the card's module
# (scripts/web/native-browser.test.velt). --all: says of every file of packages/native/src whether it is small, to find what else belongs in the list.
use strict;
use warnings;

my $src = "packages/native/src";
# Each is used alone by some test or program.
my @small = qw(persist settings-file keeper kept-file web/kept-page history pausing);
# Whoever reaches one of these has a window's whole machinery.
my @heavy = ("velvet/gpu", "velvet/scene", "velvet/text", "./stage", "./element");

my %names;    # file -> what it imports, as written
sub imports {
  my ($file) = @_;
  return $names{$file} //= do {
    open(my $in, "<", $file) or die "small-doors: no $file\n";
    local $/;
    my $text = <$in>;
    # (Not `import type`: nothing of that reaches a program.)
    [$text =~ /^(?:import|export)\s+(?!type\b)[^;]*?from\s+"([^"]+)"/mg];
  };
}
# <file>: the way to the first heavy thing, or nothing.
sub way {
  my ($file, $seen) = @_;
  return if $seen->{$file}++;
  for my $name (@{ imports($file) }) {
    my $plain = $name =~ s/\.velt$//r;
    return "$name" if grep { $plain eq $_ || ($_ !~ /^\./ && $plain =~ /^\Q$_\E(\/|$)/) } @heavy;
    my $next = $name eq "#kept" ? "$src/kept-file.velt" : $name =~ /^\./ ? ($file =~ s/[^\/]+$//r) . "$plain.velt" : next;
    $next =~ s/[^\/]+\/\.\.\///g;
    $next =~ s/\/\.\//\//g;
    my $on = way($next, $seen);
    return ($next =~ s/^\Q$src\E\///r) . " -> $on" if defined $on;
  }
  return;
}

if (@ARGV && $ARGV[0] eq "--all") {
  for my $file (sort glob("$src/*.velt $src/web/*.velt")) {
    my $on = way($file, {});
    print(($file =~ s/^\Q$src\E\///r), defined $on ? ": $on\n" : ": small\n");
  }
  exit 0;
}
my $bad = 0;
for my $name (@small) {
  my $on = way("$src/$name.velt", {});
  next unless defined $on;
  print "$src/$name.velt takes in a window's machinery: $on\n";
  $bad = 1;
}
print "velvet/native's small modules are small\n" unless $bad;
exit $bad;
