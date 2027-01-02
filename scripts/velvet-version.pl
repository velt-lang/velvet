#!/usr/bin/env perl
# scripts/velvet-version.pl [--set <number> | --apps] [folder]: Velvet's own number stands in velt.workspace.velt, and an app that uses Velvet as a
# package names it by version, "^" and that number. This finds those apps by what they name and says where a number differs, or where such
# an app is still a member of the workspace. The same for what the guides show: README.md, docs/*.md and the packages and apps of scripts/outside. --set writes a new number into all of them, --apps prints their folders and nothing else.
# `folder`: another repository than this one.
use strict; use warnings;
use File::Basename 'dirname';
my ($set, $only);
if (@ARGV && $ARGV[0] eq '--apps') { shift; $only = 1 }
if (@ARGV && $ARGV[0] eq '--set') {
  shift; $set = shift // '';
  $set =~ /^\d+\.\d+\.\d+$/ or die "velvet-version: \"$set\" is no number such as 0.2.0\n";
}
my $root = @ARGV ? shift : dirname($0) . '/..';
chdir $root or die "velvet-version: no folder $root\n";
sub text { my ($file) = @_; open my $in, '<:raw', $file or die "velvet-version: can't read $file: $!\n"; local $/; <$in> }
sub put { my ($file, $t) = @_; open my $out, '>:raw', $file or die "velvet-version: can't write $file: $!\n"; print $out $t; close $out or die "velvet-version: $file: $!\n" }

my $list = 'velt.workspace.velt';
my $space = text($list);
my ($number) = $space =~ /^  version: "([^"]+)",\r?$/m or die "velvet-version: $list has no version\n";
my ($members) = $space =~ /\bmembers:\s*\[([^\]]*)\]/ or die "velvet-version: $list has no members\n";
my %out = map { $_ => 1 } $members =~ m{"!(apps/[\w-]+)"}g;
if (defined $set) { $space =~ s/^(  version: ")[^"]+/$1$set/m; put($list, $space); $number = $set }

# One of Velvet's packages and what an app asks of it, unless that is the workspace's: `"velvet/native": "^0.1.0"`.
my $asked = qr{(?<![\w"/-])("?velvet(?:/[\w/-]+)?"?\s*:\s*")(?!workspace")([^"]*)(?=")};
my (@wrong, $apps);
# (These show such an app or a package too. What is asked of others, Velt's server say, is theirs.)
for my $file (grep { -e } 'README.md', sort(glob 'docs/*.md'), sort(glob 'scripts/outside/*/package.velt'), sort(glob 'scripts/outside/*/*/package.velt'), 'scripts/outside/many.mjs') {
  my $t = text($file);
  if (defined $set && $t =~ s/$asked/$1^$set/g) { put($file, $t) }
  my %other = map { $_ => 1 } grep { $_ ne "^$number" } map { $_->[1] } pairs($t);
  push @wrong, "$file asks for $_, and Velvet is $number (scripts/velvet-version.pl --set $number)" for sort keys %other;
}
for my $file (sort glob 'apps/*/package.velt') {
  my $app = dirname $file;
  my $t = text($file);
  if (defined $set && $t =~ s/$asked/$1^$set/g) { put($file, $t) }
  my @asks = map { $_->[1] } pairs($t);
  # (Somebody who has the app alone has no workspace around it, for none of the packages it names.)
  push @wrong, "$app is left out of $list, and asks for $_ as a member would" for $out{$app} ? $t =~ m{("?[\w/\@-]+"?)\s*:\s*"workspace"}g : ();
  if (!@asks) {
    next if !$out{$app};
    # (What an app shares with another one may need nothing of Velvet: then it has no number to name.)
    print "$app\n" if $only;
    next;
  }
  $apps++;
  print "$app\n" if $only;
  push @wrong, "$app names Velvet by version, so $list has to leave it out: \"!$app\" among its members" if !delete $out{$app};
  my %other = map { $_ => 1 } grep { $_ ne "^$number" } @asks;
  push @wrong, "$file asks for $_, and Velvet is $number (scripts/velvet-version.pl --set $number)" for sort keys %other;
}
sub pairs { my ($t) = @_; my @all; push @all, [$1, $2] while $t =~ /$asked/g; @all }
exit 0 if $only;
push @wrong, "$list leaves out $_, which isn't there" for sort grep { !-e "$_/package.velt" } keys %out;
if (@wrong) { print "$_\n" for @wrong; exit 1 }
print defined $set ? "Velvet is $number now, also for " . ($apps // 0) . " apps outside the workspace: velt install writes it into velt.lock.json\n"
  : "Velvet $number, and " . ($apps // 0) . " apps that name it so\n";
