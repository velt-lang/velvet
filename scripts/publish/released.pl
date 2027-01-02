#!/usr/bin/env perl
# scripts/publish/released.pl [--base <address>] <workspace> [<version> <folder>]: the libraries of the packages with C, in Velvet's release on GitHub, whose addresses
# stand in their manifests (`native.prebuilt`).
# Without a version: whether each such package has its address, as it has to be: one that is wrong is known only on the day.
# With one: fetches every library as anybody does, without an account, and holds it against the file of that name in the folder, byte by byte.
# --base: in place of .../releases/download, for a stand-in on this machine.
use strict; use warnings;
use Getopt::Long 'GetOptions'; use HTTP::Tiny;
my $base = 'https://github.com/velt-lang/velvet/releases/download';
GetOptions('base=s' => \$base) or exit 2;
my ($space, $version, $folder) = @ARGV;
defined $space or die "released: which workspace? See the file's beginning\n";
my $local = $base =~ m{^http://127\.0\.0\.1:\d+$};
$local || $base =~ m{^https://} or die "released: $base is neither https nor this machine\n";
delete @ENV{grep { /_proxy$/i } keys %ENV} if $local;
my $http = HTTP::Tiny->new(timeout => 600, verify_SSL => 1, max_redirect => $local ? 0 : 5);
sub text { my ($file) = @_; open my $in, '<:raw', $file or return ''; local $/; return <$in> // '' }
my ($bad, $seen) = (0, 0);
sub fault { print "released: $_[0]\n"; $bad = 1 }
for my $file (sort glob "$space/packages/*/package.velt") {
  my $t = text($file);
  my ($name) = $t =~ /^  name: "(.*)",/m or next;
  my ($targets) = $t =~ /^    targets: \[(.*?)\]/ms or next;
  (my $called = $name) =~ tr{/}{.};
  my $address = "$base/v{version}/$called-{triple}.bundle";
  my ($says) = $t =~ /^    prebuilt: \{\s*url:\s*"([^"]*)",?\s*\},/ms;
  if (($says // '') ne $address) { fault("$name: its `prebuilt` isn't $address"); next }
  for my $target ($targets =~ /"([^"]+)"/g) {
    $seen++;
    next unless defined $version;
    my $at = $address =~ s/\{version\}/$version/r =~ s/\{triple\}/$target/r;
    my $mine = text("$folder/$called-$target.bundle");
    my $answer = $http->get($at);
    if (!length $mine) { fault("$called-$target.bundle isn't in $folder") }
    elsif (!$answer->{success}) { fault("$at says $answer->{status} $answer->{reason}") }
    elsif ($answer->{content} ne $mine) { fault("$at is another one than in $folder") }
  }
}
$seen or die "released: no package with libraries in $space\n";
print "$seen libraries ", (defined $version ? 'are there as they were made' : 'have their address'), "\n" unless $bad;
exit $bad;
