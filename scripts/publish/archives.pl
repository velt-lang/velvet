#!/usr/bin/env perl
# scripts/publish/archives.pl [--day] --repository <folder> --prepared <folder> --libraries <folder> --sizes <file> <registry's address> <version> <folder that isn't there yet> <package …>:
# fetches what the registry has of each package, as velt would, puts it into that folder and says what it shouldn't carry, or lacks:
# - only package.velt, src, native, the licences and velt's two records; no test, bench, break, kept picture or file of a tool;
# - both licences of Velvet, and each licence or NOTICE that lay beside the package's manifest, byte by byte; a description, a README;
# - for each system that the prepared manifest promises, the sum of the very file in `--libraries`, and in that a library of this package and number.
#   (That its address gives that file is released.pl's.) `--prepared`: the workspace it was published from;
# - no more than the public registry takes: 16 MiB an archive, 512 KiB a README, and for one account 100 versions and 500 MiB a day;
# - no folder of a machine, and no name or address of somebody who has written here (from Git's log);
# - every package of Velvet's that it depends on is published too, and its half for a page is in it, where the repository has one beside src.
# One thing is known and may wait: that six packages lack their half for a page. Who of them does stands in publish/open.txt, `<what is said> | <what takes it
# away>`, and is shown as OPEN. Nothing else may stand there, a line that is no longer true is a fault, and with --day, on the day of publishing, so is any line.
use strict; use warnings;
use File::Basename 'dirname'; use File::Path 'make_path'; use Getopt::Long 'GetOptions'; use Digest::SHA 'sha256_hex'; use HTTP::Tiny; use JSON::PP 'decode_json';
GetOptions(day => \my $day, 'repository=s' => \my $repository, 'prepared=s' => \my $prepared, 'libraries=s' => \my $libraries, 'sizes=s' => \my $sizes) or exit 2;
my ($at, $version, $into, @names) = @ARGV;
defined $repository && defined $prepared && defined $libraries && defined $sizes && @names or die "archives: what is asked? See the file's beginning\n";
$at =~ m{^http://127\.0\.0\.1:\d+$} or die "archives: $at isn't this machine\n";
!-e $into or die "archives: $into is there already\n";
# (No proxy, and no answer that leads elsewhere.)
delete @ENV{grep { /_proxy$/i } keys %ENV};
my $http = HTTP::Tiny->new(timeout => 60, max_redirect => 0);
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

my ($bad, %size, %open, %met) = (0);
sub fault { print "     $_[0]: $_[1]\n"; $bad = 1 }
my $no_page = "its half for a page isn't in it";
my $of_page = qr{velvet/(?:core|reactive|router|rpc|use|web)};
if (open my $in, '<', "$repository/scripts/publish/open.txt") {
  while (<$in>) {
    s/\s+$//; next if /^#/ || $_ eq '';
    /^($of_page): \Q$no_page\E \| \S/ or die "archives: open.txt: this can't wait: $_\n";
    $open{$1} = 1;
    fault('scripts/publish/open.txt', "on the day nothing is open, and $1 is") if $day;
  }
}
# A package's folder in the workspace it was published from, by its name.
my %folder;
for my $file (glob "$prepared/packages/*/package.velt") { $folder{$1} = dirname $file if text($file) =~ /^  name: "(.*)",/m }
my %there = map { $_ => 1 } @names;
for my $name (@names) {
  my $index = ask("$name/index");
  my ($entry) = $index ? grep { $_->{version} eq $version } @{ decode_json($index)->{versions} } : ();
  my $archive = ask("$name/$version");
  if (!$entry || !defined $archive) { fault($name, "isn't in the registry as $version"); next }
  fault($name, 'has no description') unless length($entry->{description} // '');
  my $readme = length(ask("$name/$version/readme") // '');
  fault($name, 'has no README.md, so the registry has nothing to show') unless $readme;
  fault($name, 'has a README.md over 512 KiB, which the public registry refuses') if $readme > 512 * 1024;
  fault($name, 'is over 16 MiB, which the public registry refuses') if length $archive > 16 * 1024 * 1024;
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
      if $path =~ m{(?:^|/)(?:tests?|bench|golden|measured|browser)/|\.test\.velt$|(?:^|/)(?:mutations|left-out)\.txt$|\.new\.png$|\.DS_Store$};
    fault($name, "$path is what a build left") if $path =~ m{(?:^|/)(?:target|node_modules|\.velt)/|\.(?:o|obj|a|so|dylib|dll|pdb)$};
    search($name, $path, $file{$path});
  }
  fault($name, 'has nothing in src') unless $own;
  fault($name, "hasn't both licences of Velvet:$licence") unless $licence =~ /MIT/ && $licence =~ /APACHE/i;
  my $from = $folder{$name} // die "archives: $name isn't in $prepared\n";
  for my $own (grep { m{/(?:LICEN[CS]E|COPYING|NOTICE)[^/]*$}i && -f } glob "$from/*") {
    my ($called) = $own =~ m{([^/]+)$};
    fault($name, "$called isn't in it as it lies beside its manifest") if ($file{$called} // '') ne text($own);
  }
  # (Types for tsc, tools and tests are no part of it.)
  if ($name =~ /^$of_page$/) {
    my @page = map { m{([^/]+)$} } grep { !/\.d\.ts$/ } glob "$from/browser/*.ts";
    if (grep { my $half = $_; !grep { m{(?:^|/)\Q$half\E$} } keys %file } @page) {
      if ($open{$name}) { $met{$name} = 1; print "OPEN $name: $no_page\n" } else { fault($name, $no_page) }
    }
  }
  my @targets = targets(text("$from/package.velt"));
  fault($name, 'promises other systems than it was prepared for') if "@targets" ne join ' ', targets($file{'package.velt'} // '');
  my $record = eval { decode_json($file{'native-libraries.json'} // '') } // {};
  fault($name, 'has libraries for others than it promises') if @targets && "@{[sort @targets]}" ne join ' ', sort keys %{ $record->{libraries} // {} };
  my $bytes = 0;
  (my $called = $name) =~ tr{/}{.};
  for my $target (@targets) {
    my $made = "$libraries/$called-$target.bundle";
    if (!-s $made) { fault($name, "no library was made for $target"); next }
    my $library = text($made);
    $bytes += length $library;
    fault($name, "names another library for $target than was made") if ($record->{libraries}{$target}{archive} // '') ne 'sha256:' . sha256_hex($library);
    my %in = files($name, $library);
    my $meta = eval { decode_json($in{'native.json'} // '') } // {};
    fault($name, "the library for $target says that it is another one's")
      unless ($meta->{package} // '') eq $name && ($meta->{version} // '') eq $version && ($meta->{target} // '') eq $target;
    my @shared = grep { m{^shared/} } keys %in;
    fault($name, "there is no library in what was made for $target") if !@shared || grep { !length $in{$_} } @shared;
    search($name, "$target/$_", $in{$_}) for sort keys %in;
  }
  $size{$name} = [length $archive, scalar(keys %file), $bytes];
}
for my $name (sort keys %open) { fault('scripts/publish/open.txt', "$name is no longer so: take the line out") if $there{$name} && !$met{$name} }
open my $out, '>', $sizes or die "archives: can't write $sizes: $!\n";
my @sum = (0, 0);
for (sort keys %size) {
  my ($bytes, $files, $made) = @{ $size{$_} };
  printf $out "%-26s %10d bytes, %4d files%s\n", $_, $bytes, $files, $made ? ", libraries $made bytes" : '';
  $sum[0] += $bytes; $sum[1] += $made;
}
printf $out "%-26s %10d bytes, libraries %d bytes\n", 'all', @sum;
fault('all', scalar(@names) . ' versions: an account may publish 100 a day') if @names > 100;
fault('all', 'over 500 MiB: an account may publish no more in a day') if $sum[0] > 500 * 1024 * 1024;
print '     ', scalar(@names), " of the 100 versions that an account may publish in a day, ", int(100 * $sum[0] / (500 * 1024 * 1024) + 1), " % of the bytes\n";
exit $bad;

sub text { my ($file) = @_; open my $in, '<:raw', $file or die "archives: can't read $file: $!\n"; local $/; return <$in> // '' }
# The systems that a manifest promises libraries for.
sub targets { my ($in) = $_[0] =~ /^    targets: \[(.*?)\]/ms; return defined $in ? $in =~ /"([^"]+)"/g : () }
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
