#!/usr/bin/env perl
# scripts/publish/record.pl [--against <file> [--partial]] <registry's address> <version> [package …]: what a registry has of these packages at that version, a line
# for each: its name, `files` or a system, and the checksum of its files or of the library for that system. It only reads.
# --against: compares with such a record, and takes the packages from it. Everything has to be there and the same; with --partial what isn't there yet is counted
# and is no fault: for going on after a failure, or before the first command. That is a package without this version, and no more: one that is there has all of it.
use strict; use warnings;
use Getopt::Long 'GetOptions'; use HTTP::Tiny; use JSON::PP 'decode_json';
GetOptions('against=s' => \my $against, partial => \my $partial) or exit 2;
my ($at, $version, @names) = @ARGV;
defined $version && $at =~ m{^(?:http://127\.0\.0\.1:\d+|https://[\w.-]+)$} or die "record: an address and a version, see the file's beginning\n";
my $local = $at =~ /^http:/;
delete @ENV{grep { /_proxy$/i } keys %ENV} if $local;
my $http = HTTP::Tiny->new(timeout => 60, max_redirect => 0, verify_SSL => 1);
my %want;
if (defined $against) {
  open my $in, '<', $against or die "record: can't read $against: $!\n";
  while (<$in>) { my ($name, $what, $sum) = split or next; $want{"$name $what"} = $sum; push @names, $name if $what eq 'files' }
}
@names or die "record: of which packages?\n";
my (%have, %there);
for my $name (@names) {
  my $answer = $http->get("$at/api/v1/$name/index");
  if ($answer->{status} == 404) { next }
  $answer->{success} or die "record: $name: $at says $answer->{status} $answer->{reason}\n";
  my ($entry) = grep { $_->{version} eq $version } @{ decode_json($answer->{content})->{versions} } or next;
  $there{$name} = 1;
  $have{"$name files"} = $entry->{checksum} if $entry->{checksum};
  $have{"$name $_"} = $entry->{native}{$_} for keys %{ $entry->{native} // {} };
}
if (!defined $against) {
  my @missing = grep { !$have{"$_ files"} } @names;
  print "$_ $have{$_}\n" for sort keys %have;
  die "record: not there: @missing\n" if @missing;
  exit 0;
}
my $bad = 0;
for (sort keys %want) {
  my ($name) = split;
  if (!defined $have{$_}) { if (!$partial || $there{$name}) { print "$_: isn't there", ($there{$name} ? ', though the version is' : ''), "\n"; $bad = 1 } }
  elsif ($have{$_} ne $want{$_}) { print "$_: is another one than in $against\n"; $bad = 1 }
}
for (sort keys %have) { if (!defined $want{$_}) { print "$_: is there, and not in $against\n"; $bad = 1 } }
# (Packages and libraries apart: a registry that has libraries itself lists one for each system. Ours lie in our release, and their sums in the packages.)
my @of = ([packages => grep { / files$/ } keys %want], [libraries => grep { !/ files$/ } keys %want]);
print join(', ', map { my ($what, @all) = @$_; @all ? scalar(grep { defined $have{$_} } @all) . ' of ' . @all . " $what" : () } @of), " are there\n";
exit $bad;
