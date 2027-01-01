#!/usr/bin/env perl
# scripts/rename/rename-3d.pl [--folder]: gives the package velvet/scene3d, and all below it, its new name: velvet/3d, in every file that Git knows.
# --folder: then its folder, packages/scene3d, which becomes packages/3d, and what its files, messages and shaders' parts say by that word.
# It is run on a branch whose files are all committed, and commits nothing itself; a second run changes nothing. Before two
# branches are merged it is run on both, so that both sides have made the same change. After it: scripts/rename/after.sh.
use strict; use warnings;
use File::Basename 'dirname';
my $folder = @ARGV && $ARGV[0] eq '--folder';
chdir dirname($0) . '/../..' or die "rename-3d: no repository\n";

# Files that tell what was, or are made anew; what has to know both names; and this folder.
my $kept = qr{^(?:docs/spikes/|parked/|scripts/rename/|scripts/round-cost\.sh$|scripts/rename-to-velvet\.py$|velt\.lock\.json$)};

sub git { open my $in, '-|', 'git', @_ or die "rename-3d: git: $!\n"; local $/ = "\0"; my @all = map { chomp; $_ } <$in>; close $in or die "rename-3d: git @_ failed\n"; @all }
die "rename-3d: commit first: there are changes\n" if grep { !m{^\?\?} } git('status', '--porcelain', '-z');

if ($folder && -e 'packages/scene3d/package.velt') {
  # (One by one: a folder packages/3d may be there already, with what a build left in it on another branch. Git doesn't know that.)
  die "rename-3d: packages/3d is there already\n" if -e 'packages/3d/package.velt';
  mkdir 'packages/3d';
  for my $part (sort { $a cmp $b } keys %{{ map { m{^packages/scene3d/([^/]+)} ? ($1 => 1) : () } git('ls-files', '-z', 'packages/scene3d') }}) {
    system('git', 'mv', "packages/scene3d/$part", "packages/3d/$part") == 0 or die "rename-3d: git mv failed\n";
  }
  # (What a build left would stay behind as a folder that looks like a package.)
  rename 'packages/scene3d/target', 'packages/3d/target' if -e 'packages/scene3d/target' && !-e 'packages/3d/target';
  rmdir 'packages/scene3d';
}

my ($files, $places) = (0, 0);
for my $file (git('ls-files', '-z')) {
  next if $file =~ $kept || -l $file || !-f $file;
  open my $in, '<:raw', $file or die "rename-3d: can't read $file: $!\n";
  my $t = do { local $/; <$in> // '' };
  close $in;
  next if $t =~ /\0/;
  my $was = $t;
  # (Also where a slash stands behind a stroke, as in a pattern.)
  $places += $t =~ s{(?<![\w-])velvet(\\?/)scene3d(?![\w-])}{velvet${1}3d}g;
  # (The table of the layers, and what tries it, name the packages without velvet/.)
  $places += $t =~ s{`scene3d(?=/[\w/-]+`|`)}{`3d}g if $file =~ m{^(?:docs/layers\.md|scripts/layers-test\.sh)$};
  # (A circle is told from the first of its names in the alphabet.)
  $places += $t =~ s{'a circle: velvet/math > velvet/3d/ways > velvet/math'}{'a circle: velvet/3d/ways > velvet/math > velvet/3d/ways'} if $file eq 'scripts/layers-test.sh';
  if ($folder) {
    # The folder in a path, a part of the shaders or a pass, and the word that a file or a message begins with.
    $places += $t =~ s{(?<![\w-])scene3d(?=\\?/|:|(?: \((?:internal|tests|tool|bench)\)))}{3d}g;
    $places += $t =~ s{(?<=\bpackages/)scene3d(?![\w-])}{3d}g;
    $places += $t =~ s{velvet-scene3d(?=-)}{velvet-3d}g;
    # Where it is told of: the package.
    $places += $t =~ s{(?<![\w/-])scene3d(?![\w/-])}{velvet/3d}g;
  }
  next if $t eq $was;
  $t =~ s<(\b(?:dependencies|devDependencies): \{|\ballowNative: \[)([^{}\[\]]*)(?=[\}\]])><$1 . ordered($2)>ge if $file =~ m{(?:^|/)package\.velt$};
  open my $out, '>:raw', $file or die "rename-3d: can't write $file: $!\n";
  print $out $t;
  close $out or die "rename-3d: $file: $!\n";
  $files++;
}
print "rename-3d: $files files, $places places\n";

# The names in a manifest's list stand in the order of the alphabet.
sub ordered {
  my ($in) = @_;
  return $in if $in =~ m{//};
  my ($before, $after) = $in =~ /^(\s*).*?(,?\s*)$/s;
  my @all = grep { /\S/ } map { s/^\s+|\s+$//gr } split /,/, $in;
  my $key = sub { $_[0] =~ s/^"//r };
  $before . join($in =~ /\n/ ? ",$before" : ', ', sort { $key->($a) cmp $key->($b) } @all) . $after;
}
