#!/usr/bin/env perl
# scripts/outside/parts.pl <new folder> [root]: makes programs of the blocks of code that are only a part: all of a package's README.md but its first example, which is a program of
# its own (publish/first-example.pl), and all in docs/framework, docs/kit.md and docs/window-more.md. Each file of scripts/outside/parts is what such a block takes for granted, and its line
# `//= <page> <n>` stands for the page's n-th block of ts, tsx or velt, word by word; in docs/kit.md, which a script makes, `//= docs/kit.md Button` is the one under that heading. Who adds a block writes such a file. Said, and then this ends with 1: a block that no program
# has, a line for a block that isn't there, and one in a file that nobody compiles. What is compiled is in the new folder's `programs`, one a line: each src/….velt by
# itself, and tests/….test.velt, which are run. A .ts is compiled where one of those imports it.
use strict; use warnings;
use File::Basename 'dirname'; use File::Path 'make_path';
use lib dirname(__FILE__); use Blocks;
my ($to, $root) = (shift // die("usage: parts.pl <new folder> [root]\n"), shift // dirname($0) . '/../..');
sub text { my ($file) = @_; open my $in, '<:raw', $file or die "parts: no $file\n"; local $/; my $t = <$in> // ''; $t =~ s/\r//g; $t }

my (%blocks, %taken, @faults);
for my $file (sort(glob("$root/packages/*/README.md"), glob("$root/docs/framework/*.md"), grep { -e } "$root/docs/kit.md", "$root/docs/window-more.md")) {
  my $page = $file =~ s{^\Q$root\E/}{}r;
  my @all = eval { Blocks::blocks(text($file)) };
  if ($@) { push @faults, "$page, $@" =~ s/\n//r; next }
  my $all = text($file);
  for (grep { $_->{n} } @all) {
    my ($under) = $page eq 'docs/kit.md' ? substr($all, 0, $_->{before}) =~ /.*^## (\w+)$/ms : $_->{n};
    push @faults, "$page: a second block under $under" if defined $blocks{"$page $under"};
    $blocks{"$page $under"} = $_->{code};
  }
  my $first = $page =~ /^packages/ ? Blocks::example(@all) : undef;
  $taken{"$page $first->{n}"} = 1 if $first;
}

my $parts = "$root/scripts/outside/parts";
# All files under a folder. (A folder that can't be read is no empty one.)
sub files {
  my ($at) = @_; opendir my $in, "$parts/$at" or die "parts: can't read $parts/$at: $!\n";
  map { my $it = $at eq '' ? $_ : "$at/$_"; -d "$parts/$it" ? files($it) : $it } sort grep { !/^\.\.?$/ } readdir $in;
}
my @files = files(''); my %text = map { $_ => text("$parts/$_") } @files;
my @programs = grep { m{^src/.*\.velt$} || m{^tests/[^/]+\.test\.velt$} } @files;
push @faults, 'there is no program at all' if !@programs;
# Each of them, and what they import by a path.
my %compiled; my @next = @programs;
while (defined(my $file = shift @next)) {
  next if $compiled{$file}++;
  my $text = $text{$file} =~ s{^//= (.+)$}{$blocks{$1} // ''}gmer;
  $text =~ s{/\*.*?\*/|^\s*//[^\n]*}{}gms;
  while ($text =~ /^(?:import|export)\b[^;"]*?\bfrom "(\.[^"]*)"/mg) {
    my @at = split m{/}, dirname($file);
    for (split m{/}, $1) { if ($_ eq '..') { pop @at } elsif ($_ ne '.') { push @at, $_ } }
    my $at = join '/', @at;
    push @next, grep { exists $text{$_} } "$at.velt", "$at.ts";
  }
}
for my $file (@files) {
  my $text = $text{$file};
  $text =~ s{^//= (.+)\n}{
    if (!$compiled{$file}) { push @faults, "$file: nobody compiles this file, and it has the block $1"; '' }
    elsif (defined $blocks{$1}) { $taken{$1} = 1; $blocks{$1} } else { push @faults, "$file: there is no block $1"; '' }
  }gme;
  make_path(dirname "$to/$file");
  open my $out, '>:raw', "$to/$file" or die "parts: can't write $to/$file: $!\n"; print $out $text; close $out or die "parts: can't write $to/$file: $!\n";
}
open my $list, '>:raw', "$to/programs" or die "parts: can't write $to/programs: $!\n"; print $list "$_\n" for @programs; close $list or die "parts: $!\n";
push @faults, map { "$_: no program of scripts/outside/parts has this block" } grep { !$taken{$_} } sort keys %blocks;
if (@faults) { print "parts: $_\n" for @faults; exit 1 }
print 'parts: ', scalar(keys %blocks), " blocks of code, each in a program\n";
