#!/usr/bin/env perl
# scripts/outside/reaches.pl <an app's folder> …: which of its scripts (.mjs, .js, .ts, .tsx) take something by a path out of it: what a user who has the
# app alone hasn't got. It prints each and ends with 1. (For a file of Velt the compiler says so.)
use strict; use warnings;
use File::Basename 'dirname';
use File::Find 'find';

my $bad = 0;
for my $app (@ARGV) {
  die "reaches: no folder $app\n" if !-d $app;
  find({ no_chdir => 1, wanted => sub {
    if (-d && m{/(?:target|node_modules)$}) { $File::Find::prune = 1; return }
    return if !-f || !/\.(?:mjs|cjs|js|tsx?)$/;
    my $file = $_;
    open my $in, '<:raw', $file or die "reaches: can't read $file: $!\n";
    my $text = do { local $/; <$in> };
    my $here = substr dirname($file), length $app;
    while ($text =~ /(?:\b(?:from|import)\s*\(?\s*|\bnew URL\(\s*)(["'])(\.\.?\/[^"'\n]*)\1/g) {
      my $said = $2;
      my $deep = () = $here =~ m{/[^/]+}g;
      for my $part (split m{/}, $said) {
        $deep += $part eq '..' ? -1 : $part eq '.' || $part eq '' ? 0 : 1;
        next if $deep >= 0;
        print "$file: $said leads out of the app\n"; $bad = 1; last;
      }
    }
  } }, $app);
}
exit $bad;
