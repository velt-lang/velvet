#!/usr/bin/env perl
# scripts/asks-system.pl [folder]: refuses code that reads which system the program was built for (`systemName()`, a window's `systemBuiltFor`). Our
# code does the same on every system, and what differs is done in velvet/platform; only looks may differ, and a kit's provider sees to those
# (docs/epics/E9-adapt.md). An app says how its looks differ in `adapt`. Tests may read it. `folder`: another repository than this one.
use strict; use warnings;
use File::Basename 'dirname';
use File::Find 'find';
my $root = @ARGV ? shift : dirname($0) . '/..';
chdir $root or die "asks-system: no folder $root\n";
# Who hands it on, and the one who reads it.
my %may = map { $_ => 1 } qw(packages/native/src/app-window.velt packages/native/src/phone-mode.velt packages/kit/src/adapt.velt);
my $bad = 0;
my @folders = grep { -d } qw(packages apps);
find({ no_chdir => 1, preprocess => sub { sort grep { !/^(tests|target|node_modules|\.git)$/ } @_ }, wanted => sub {
  return if !/\.(velt|tsx?)$/ || m{^packages/platform/} || $may{$_} || !-f;
  open my $in, '<:raw', $_ or die "asks-system: can't read $_: $!\n";
  while (my $line = <$in>) {
    next if $line =~ m{^\s*(//|/?\*)}; # a comment
    next unless $line =~ /\b(systemName(?:ForTest)?|systemBuiltFor|vui_(?:os_|test_)?built_for)\b/;
    print "$_:$.: $1: code never asks which system it is on; looks say it in `adapt` (scripts/asks-system.pl)\n";
    $bad = 1;
  }
} }, @folders) if @folders;
exit $bad;
