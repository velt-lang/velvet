#!/usr/bin/env perl
# scripts/outside/parts.pl <new folder> [root]: makes programs of the blocks of code that are only a part: all of a package's README.md but its first one, which is a program of its
# own (publish/first-example.pl), and all in docs/framework. Each file of scripts/outside/parts is what such a block takes for granted, and its line
# `//= <page> <n>` stands for the page's n-th block of ts, tsx or velt, word by word. Who adds a block writes such a file: one that no file has, and a line
# for a block that isn't there, are named, and this ends with 1. (outside-test.sh then has `velt check` look at them.)
use strict; use warnings;
use File::Basename 'dirname'; use File::Find 'find'; use File::Path 'make_path';
my ($to, $root) = (shift // die("usage: parts.pl <new folder> [root]\n"), shift // dirname($0) . '/../..');
sub text { my ($file) = @_; open my $in, '<:raw', $file or die "parts: no $file\n"; local $/; my $t = <$in>; $t =~ s/\r//g; $t }

my (%blocks, %taken, @faults);
for my $file (sort(glob("$root/packages/*/README.md"), glob("$root/docs/framework/*.md"))) {
  my $page = $file =~ s{^\Q$root\E/}{}r; my $n = 0;
  my $text = text($file);
  while ($text =~ /^```(\w*)\n(.*?)^```$/msg) { my ($kind, $code) = ($1, $2); $blocks{"$page " . ++$n} = $code if $kind =~ /^(?:tsx?|velt)$/ }
  $taken{"$page 1"} = 1 if $page =~ /^packages/;
}
my $parts = "$root/scripts/outside/parts"; my @files;
find({ no_chdir => 1, wanted => sub { push @files, $_ if -f } }, $parts);
for my $file (sort @files) {
  my $name = $file =~ s{^\Q$parts\E/}{}r; my $text = text($file);
  $text =~ s{^//= (.+)\n}{ if (defined $blocks{$1}) { $taken{$1} = 1; $blocks{$1} } else { push @faults, "$name: there is no block $1"; '' } }gme;
  make_path(dirname "$to/$name");
  open my $out, '>:raw', "$to/$name" or die "parts: can't write $to/$name: $!\n"; print $out $text;
}
push @faults, map { "$_: no file of scripts/outside/parts has this block" } grep { !$taken{$_} } sort keys %blocks;
if (@faults) { print "parts: $_\n" for @faults; exit 1 }
print 'parts: ', scalar(keys %blocks), " blocks of code, each in a program\n";
