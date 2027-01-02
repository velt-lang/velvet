#!/usr/bin/env perl
# scripts/outside/first-app.pl <README.md> <folder>: writes the app that README.md's part "Your first app" describes into the folder, word by word, and
# prints the commands it gives for it, one a line, without "velt". The part has three blocks of code: src/main.velt with the Counter,
# package.velt, and the commands. Two read it: outside-test.sh, which has the packages from this checkout, and publish-rehearsal.sh, which
# installs them by version.
use strict; use warnings;
use File::Path 'make_path';
my ($readme, $app) = @ARGV;
open my $in, '<:raw', $readme or die "first-app: can't read $readme\n";
my $text = do { local $/; <$in> }; $text =~ s/\r//g;
sub old { die "first-app: README.md, \"Your first app\": $_[0]\n" }
my ($part) = $text =~ /^## Your first app\n(.*?)(?=^## |\z)/ms or old('there is no such part');
my @blocks = $part =~ /^```\w+\n(.*?)^```$/msg;
@blocks == 3 or old('it has ' . @blocks . ' blocks of code and not three');
my ($main, $package, $commands) = @blocks;
$main =~ /^const Counter = component/m or old("the first block isn't the Counter");
$package =~ /^  name: "counter",$/m or old("the second block isn't package.velt");
my @do = split /\n/, $commands;
# (What stands in a README runs here: nothing but these.)
/^velt (?:install|run)$/ or old("another command than this runs: $_") for @do;
"@do" eq 'velt install velt run' or old("its commands aren't an install and a run");
make_path("$app/src");
sub put { my ($to, $what) = @_; open my $out, '>:raw', $to or die "first-app: can't write $to: $!\n"; print $out $what }
put("$app/src/main.velt", $main); put("$app/package.velt", $package);
print s/^velt //r, "\n" for @do;
