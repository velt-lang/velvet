#!/usr/bin/env perl
# scripts/publish/first-example.pl <folder of a package> <folder of an empty app>: writes the app that the package's README.md describes, and prints
# the commands that README gives for it, one a line, without "velt": `add …` first, then what is done with its first example.
# What README.md has to have: its name as the heading; a line that begins with "**Runs on:**"; `velt add <package>` in a block of `sh`; and a
# block of `ts` or `tsx`, the first of which is the example. What package.velt takes besides stands before that as `allowNative: […]` and `jsx: {…}`.
# An example whose first line is a comment with a file's name (`// tests/first.test.velt`) is that file, any other src/main.velt. A test is run.
# A block of `text` right after it is what it prints, and it is run too. What is for a page alone, or is no program, is checked. All else is built.
use strict; use warnings;
use File::Basename 'dirname'; use File::Path 'make_path';
use lib dirname(__FILE__) . '/../outside'; use Blocks;
my ($package, $app) = @ARGV;
sub text { my ($file) = @_; open my $in, '<:raw', $file or die "no $file\n"; local $/; my $t = <$in>; $t =~ s/\r//g; $t }
my $readme = text("$package/README.md");
my ($name) = text("$package/package.velt") =~ /^  name: "(.*)",$/m or die "$package has no name\n";
sub wrong { die "its README.md $_[0]\n" }
$readme =~ /\A# \Q$name\E\n/ or wrong("doesn't begin with \"# $name\"");
$readme =~ /^\*\*Runs on:\*\* \S/m or wrong('doesn\'t say what it runs on ("**Runs on:** …")');
my @blocks = eval { Blocks::blocks($readme) }; wrong("has, in $@") if $@;
my ($shell) = map { $_->{code} } grep { $_->{kind} eq 'sh' } @blocks;
# (With what has to be there beside it, such as the package whose tags its example writes.)
# Nothing but that, and packages of Velvet's: what stands in a README runs here.
my @add = ($shell // '') =~ /^velt (add .+)$/mg;
for (split /\n/, $shell // '') {
  m{^velt add (?:--dev )?velvet(?:/[a-z0-9-]+)+$} || $_ eq 'velt build --release --host velvet/wasm' or wrong("has another command than this runs: $_");
}
(grep { /^add (?:--dev )?\Q$name\E$/ } @add) or wrong("doesn't say `velt add $name` in its first block of sh");
my $first = Blocks::example(@blocks); my ($before, $example, $prints);
if ($first) {
  ($before, $example) = (substr($readme, 0, $first->{before}), $first->{code});
  # (What it prints stands right after it, with nothing but empty lines between.)
  my ($next) = grep { $_->{before} > $first->{before} } @blocks;
  $prints = $next->{code} if $next && $next->{kind} eq 'text' && substr($readme, $first->{before}, $next->{before} - $first->{before}) =~ /\n[\s>]*(?:`{3,}|~{3,})\s*\z/;
}
# (The one package that is a page, and nothing to import, has a command in its example's place.)
my ($host) = $shell =~ /^velt (build .*--host .*)$/m;
defined $example || defined $host or wrong('has no example');
$before //= $readme; $example //= "function main() {}\n";
my ($native) = $before =~ /`(allowNative: \[[^`]*\])`/;
my ($jsx) = $before =~ /`(jsx: \{[^`]*\})`/;

my ($file) = $example =~ m{\A// ([\w./-]+\.velt)$}m;
$file //= 'src/main.velt';
make_path("$app/src", dirname "$app/$file");
sub put { my ($to, $t) = @_; open my $out, '>:raw', $to or die "can't write $to: $!\n"; print $out $t }
put("$app/$file", $example);
put("$app/src/main.velt", "function main() {}\n") if $file ne 'src/main.velt';
my $also = join '', map { defined $_ ? "  $_,\n" : '' } $jsx, $native;
put("$app/package.velt", <<"END");
import type { Package } from "velt/package";

export const pkg: Package = {
  name: "first",
  version: "1.0.0",
$also};
END
put("$app/prints.txt", $prints) if defined $prints;
print "$_\n" for @add;
if (defined $host) { print "$host\n" }
elsif ($file =~ /\.test\.velt$/) { print "test $file\n" }
elsif (defined $prints) { print "run $file\n" }
elsif ($file ne 'src/main.velt' || $example =~ m{velvet/web/(?:router/)?page\b} || $example !~ /\bfunction main\b/) { print "check $file\n" }
else { print "build\n" }
