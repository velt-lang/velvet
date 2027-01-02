#!/usr/bin/env perl
# scripts/publish/archives.pl --repository <folder> --sizes <file> <registry's address> <version> <folder that isn't there yet> <package …>:
# fetches what the registry has of each package, as velt would, puts it into that folder and says what it shouldn't carry, or lacks:
# - only package.velt, src, native, the licences and velt's two records; no test, bench, break, kept picture or file of a tool;
# - both licences of Velvet; a description, a README, and a library for each system it promises;
# - no folder of a machine, and no name or address of somebody who has written here (from Git's log);
# - every package of Velvet's that it depends on is published too.
use strict; use warnings;
use File::Basename 'dirname'; use File::Path 'make_path'; use Getopt::Long 'GetOptions'; use HTTP::Tiny; use JSON::PP 'decode_json';
GetOptions('repository=s' => \my $repository, 'sizes=s' => \my $sizes) or exit 2;
my ($at, $version, $into, @names) = @ARGV;
defined $repository && defined $sizes && @names or die "archives: what is asked? See the file's beginning\n";
$at =~ m{^http://127\.0\.0\.1:\d+$} or die "archives: $at isn't this machine\n";
!-e $into or die "archives: $into is there already\n";
delete @ENV{qw(http_proxy HTTP_PROXY all_proxy ALL_PROXY)};
my $http = HTTP::Tiny->new(timeout => 60);
sub ask {
  my ($path) = @_;
  my $answer = $http->get("$at/api/v1/$path");
  return $answer->{success} ? $answer->{content} : undef;
}

# Who has written here: every word of their names that is long enough to mean them, and their addresses. (GitHub's own name and a tool's are nobody's.)
my %who;
for (split /\n/, `git -C "$repository" log --format='%an|%ae%n%cn|%ce'`) {
  my ($name, $mail) = split /\|/;
  next if $name =~ /^(?:GitHub|Claude|codex)$/i || $name =~ /\[bot\]$/;
  $who{$_} = 1 for grep { length > 4 } split(/\s+/, $name), $mail;
  $who{$1} = 1 if $mail =~ /^\d+\+([\w-]{5,})@/;
}
%who or die "archives: Git's log names nobody, so nobody would be found\n";
my $who = join '|', map { quotemeta } sort keys %who;
# A folder of somebody's: the part after it is a name. (`you`, `me` and the like stand in examples.)
my $folder = qr{(?<![\w.])(?:/home/|/Users/|[A-Za-z]:[\\/]{1,2}Users[\\/]{1,2}|/root/)(?!(?:you|me|user|name|somebody|anna|a|x)\b)[\w.-]+};

my ($bad, %size) = (0);
sub fault { print "     $_[0]: $_[1]\n"; $bad = 1 }
my %there = map { $_ => 1 } @names;
for my $name (@names) {
  my $index = ask("$name/index");
  my ($entry) = $index ? grep { $_->{version} eq $version } @{ decode_json($index)->{versions} } : ();
  my $archive = ask("$name/$version");
  if (!$entry || !defined $archive) { fault($name, "isn't in the registry as $version"); next }
  fault($name, 'has no description') unless length($entry->{description} // '');
  fault($name, 'has no README.md, so the registry has nothing to show') unless length(ask("$name/$version/readme") // '');
  for (sort keys %{ $entry->{dependencies} // {} }) { fault($name, "needs $_, which isn't published") if m{^velvet/} && !$there{$_} }

  my %file = files($name, $archive);
  my ($own, $licence) = (0, '');
  for my $path (sort keys %file) {
    my $to = "$into/$name/$path";
    make_path(dirname $to);
    open my $out, '>:raw', $to or die "archives: can't write $to: $!\n"; print $out $file{$path}; close $out;
    $own++ if $path =~ m{^src/.*\.(?:velt|mjs)$};
    if ($path =~ m{^[^/]*(?:LICEN[CS]E|COPYING|NOTICE)[^/]*$}i) { $licence .= " $path"; next }
    fault($name, "$path: what is that for?") unless $path =~ m{^(?:src|native)/} || $path =~ /^(?:package\.velt|c-headers\.json|native-libraries\.json)$/;
    fault($name, "$path is for tests, benches or tools of ours")
      if $path =~ m{(?:^|/)(?:tests?|bench|golden|measured|browser)/|\.test\.velt$|(?:^|/)(?:mutations|left-out)\.txt$|\.new\.png$|\.DS_Store$|(?:^|/)tests?\.velt$};
    fault($name, "$path is what a build left") if $path =~ m{(?:^|/)(?:target|node_modules|\.velt)/|\.(?:o|obj|a|so|dylib|dll|pdb)$};
    search($name, $path, $file{$path});
  }
  fault($name, 'has nothing in src') unless $own;
  fault($name, "hasn't both licences of Velvet:$licence") unless $licence =~ /MIT/ && $licence =~ /APACHE/i;

  my ($targets) = ($file{'package.velt'} // '') =~ /^    targets: \[(.*?)\]/ms;
  my @targets = defined $targets ? $targets =~ /"([^"]+)"/g : ();
  my $libraries = 0;
  for my $target (@targets) {
    my $library = ask("$name/$version/native/$target");
    if (!defined $library) { fault($name, "has no library for $target"); next }
    $libraries += length $library;
    my %in = files($name, $library);
    search($name, "$target/$_", $in{$_}) for sort keys %in;
  }
  $size{$name} = [length $archive, scalar(keys %file), $libraries];
}
open my $out, '>', $sizes or die "archives: can't write $sizes: $!\n";
my @sum = (0, 0);
for (sort keys %size) {
  my ($bytes, $files, $libraries) = @{ $size{$_} };
  printf $out "%-26s %10d bytes, %4d files%s\n", $_, $bytes, $files, $libraries ? ", libraries $libraries bytes" : '';
  $sum[0] += $bytes; $sum[1] += $libraries;
}
printf $out "%-26s %10d bytes, libraries %d bytes\n", 'all', @sum;
exit $bad;

# The files of an archive: a first line, then for each its path, its length and its bytes.
sub files {
  my ($name, $bytes) = @_;
  my ($from, %file) = (length "VELTPKG1\n");
  substr($bytes, 0, $from) eq "VELTPKG1\n" or die "archives: $name isn't an archive that this can read\n";
  while ($from < length $bytes) {
    my @line;
    for (1, 2) {
      my $end = index $bytes, "\n", $from;
      $end >= 0 or die "archives: $name ends too early\n";
      push @line, substr $bytes, $from, $end - $from;
      $from = $end + 1;
    }
    $file{$line[0]} = substr $bytes, $from, $line[1]; $from += $line[1];
  }
  return %file;
}
sub search {
  my ($name, $path, $bytes) = @_;
  my %said;
  while ($bytes =~ /($folder)/g) { fault($name, "$path names a folder of a machine: $1") unless $said{$1}++ }
  while ($bytes =~ /\b($who)\b/g) { fault($name, "$path names a person") unless $said{person}++ }
}
