#!/usr/bin/env perl
# scripts/publish/locked.pl <velt.lock.json> <version>: whether every one of Velvet's packages in that lock has that version. Names those that haven't.
use strict; use warnings;
use JSON::PP 'decode_json';
my ($file, $want) = @ARGV;
open my $in, '<:raw', $file or die "locked: can't read $file: $!\n";
my $lock = do { local $/; decode_json(<$in>) };
my ($seen, $bad) = (0, 0);
# (Wherever in it a package stands: by its name as a key, or in a field.)
sub look {
  my ($at, $name) = @_;
  if (ref $at eq 'ARRAY') { look($_, '') for @$at; return }
  return unless ref $at eq 'HASH';
  $name = $at->{name} if defined $at->{name} && !ref $at->{name};
  if ($name =~ m{^velvet/} && defined $at->{version} && !ref $at->{version}) {
    $seen++;
    if ($at->{version} ne $want) { print "locked: $name is at $at->{version}, not $want\n"; $bad = 1 }
  }
  look($at->{$_}, $_) for sort keys %$at;
}
look($lock, '');
if (!$seen) { print "locked: no package of Velvet in $file\n"; $bad = 1 }
exit $bad;
