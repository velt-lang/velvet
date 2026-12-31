#!/usr/bin/env perl
# scripts/web/host-modules.pl [folder]: whether each function that a package asks of a page (`declare host("velvet:…")`) has its JavaScript, in
# the file that `hostModules` of its package.velt names for that module, and whether that file gives nothing that nobody asks for.
# `folder`: another repository than this one. It reads the text only: a function stands in a line of its own in `const imports = { … }`, or
# in one that begins with `imports.`, or in the list of those that say they aren't there.
use strict; use warnings;
use File::Basename 'dirname';
use File::Find 'find';
my $root = @ARGV ? shift : dirname($0) . '/../..';
chdir $root or die "host-modules: no folder $root\n";
sub text { my ($file) = @_; open my $in, '<:raw', $file or return; local $/; my $t = <$in>; $t =~ s/\r//g; $t }

my (@wrong, $count);
for my $manifest (sort glob 'packages/*/package.velt') {
  my $folder = dirname $manifest;
  my ($map) = text($manifest) =~ /\bhostModules:\s*\{([^}]*)\}/;
  my %file = ($map // '') =~ /"?([\w:-]+)"?:\s*"([^"]+)"/g;
  my %asked;
  find({ no_chdir => 1, wanted => sub {
    return if !/\.velt$/;
    my $t = text($_);
    $asked{$1}{$2} = 1 while $t =~ /^declare host\("([^"]+)"\)\s+(?:async\s+)?function\s+(\w+)/mg;
  } }, "$folder/src") if -d "$folder/src";
  for my $module (sort keys %{ { %file, %asked } }) {
    if (!$file{$module}) { push @wrong, "$folder asks for \"$module\", and its hostModules don't name it"; next }
    if (!$asked{$module}) { push @wrong, "$folder names \"$module\" in hostModules, and asks for nothing of it"; next }
    my $at = "$folder/" . $file{$module} =~ s{^\./}{}r;
    my $js = text($at);
    if (!defined $js) { push @wrong, "$at isn't there"; next }
    push @wrong, "$at has no default export" if $js !~ /^export default function \w+\(/m;
    my %has;
    my ($list) = $js =~ /^  const imports = \{\n(.*?)^  \};/ms;
    $has{$1} = 1 while ($list // '') =~ /^    (?:async )?(\w+)[:(,]/mg;
    $has{$1} = 1 while $js =~ /^  imports\.(\w+) = /mg;
    $js =~ /^  for \(const name of \[([^\]]*)\]\) imports\[name\]/m and do { my $l = $1; $has{$1} = 1 while $l =~ /"(\w+)"/g };
    push @wrong, map { "$at lacks $_" } grep { !$has{$_} } sort keys %{ $asked{$module} };
    push @wrong, map { "$at gives $_, which nobody asks for" } grep { !$asked{$module}{$_} } sort keys %has;
    $count += keys %{ $asked{$module} };
  }
}
if (@wrong) { print "$_\n" for @wrong; exit 1 }
die "host-modules: no package asks a page for anything\n" if !$count;
print "$count functions of the page, each with its JavaScript\n";
