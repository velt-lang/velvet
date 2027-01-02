#!/usr/bin/env perl
# scripts/publish/notices.pl [--write] [folder]: a package that has work of others keeps their licences in its folder licences/, one file each, and Velt publishes
# no such folder: only files with a licence's name beside package.velt. So its NOTICE has all of them in one, made by this from that folder and, where
# SOURCES.txt says so line by line, which file is whose. Without --write it says where a NOTICE is another than that, or where Velvet's own two licences
# aren't beside it: with one file of its own there, Velt no longer adds those of the workspace. `folder`: another repository than this one.
use strict; use warnings;
use File::Basename qw(basename dirname);
my $write = @ARGV && $ARGV[0] eq '--write' ? shift : '';
chdir(@ARGV ? shift : dirname($0) . '/../..') or die "notices: no such folder\n";
sub text { my ($file) = @_; open my $in, '<:raw', $file or return ''; local $/; my $t = <$in> // ''; $t =~ s/\r//g; return $t }
sub put { my ($file, $t) = @_; open my $out, '>:raw', $file or die "notices: can't write $file: $!\n"; print $out $t }
my ($bad, $seen) = (0, 0);
for my $folder (sort glob 'packages/*/licences') {
  my $package = dirname $folder;
  my ($name) = text("$package/package.velt") =~ /^  name: "(.*)",$/m or die "notices: $package has no name\n";
  $seen++;
  my $t = "$name is Velvet's, under the MIT licence (LICENSE-MIT) or the Apache License 2.0 (LICENSE-APACHE), as you choose. In it, or in what its tests\n"
    . "compare it with, is work of others, whose licences follow. Who hands on a program with it hands them on too.\n";
  my $whose = join '', grep { / \| .* \| / } text("$package/SOURCES.txt") =~ /^(.*\n)/mg;
  $t .= "\n" . '=' x 80 . "\nWhose each file is\n\n$whose" if $whose ne '';
  for my $file (sort glob "$folder/*.txt") {
    my $own = text($file); $own =~ s/\s*\z/\n/;
    $t .= "\n" . '=' x 80 . "\n" . basename($file, '.txt') . "\n\n$own";
  }
  my %is = ("$package/NOTICE" => $t, map { ("$package/$_" => text($_)) } 'LICENSE-MIT', 'LICENSE-APACHE');
  for my $file (sort keys %is) {
    next if text($file) eq $is{$file};
    if ($write) { put($file, $is{$file}); next }
    print "notices: $file isn't what it should be: scripts/publish/notices.pl --write\n"; $bad = 1;
  }
}
$seen or die "notices: no package with a folder licences\n";
exit $bad;
