#!/usr/bin/env perl
# scripts/function-casts.pl [folder]: refuses `x as () => T`, and `x as Name` where Name is a function type, in the framework's own source. A function
# that comes out of an `any` so makes Velt take every function with fewer parameters in the WHOLE program for one that may hide some, and an app's
# `onPress={() => …}` is refused then, far from here. No test of the core sees it, as it takes a program with handlers.
# Call what is in the `any` instead: `(f as any)(x) as T`. `folder`: another repository than this one.
use strict; use warnings;
use File::Basename 'dirname';
use File::Find 'find';
my $root = @ARGV ? shift : dirname($0) . '/..';
chdir $root or die "function-casts: no folder $root\n";
# These are there and do no harm: what they are given takes just as many parameters.
my %known = map { $_ => 1 } (
  'packages/reactive/src/offers.velt Handler',
  'packages/core/src/stays/inject.velt Use',
  'packages/core/src/stays/ref.velt Told',
);
my @folders = grep { -d } map { "$_/src" } glob('packages/{reactive,core,use,router,rpc,session,headless} packages/web*');
my %text;
find({ no_chdir => 1, wanted => sub {
  # (A package's `src/page` is its half for a page, TypeScript that no Velt program is made of.)
  return unless /\.(velt|tsx?)$/ && !/\.d\.ts$/ && !m{/src/page/} && -f;
  open my $in, '<:raw', $_ or die "function-casts: can't read $_: $!\n";
  local $/; my $t = <$in>;
  # Comments and texts away, their lines stay.
  $t =~ s{("(?:[^"\\\n]|\\.)*+"|'(?:[^'\\\n]|\\.)*+')|(//[^\n]*|/\*.*?\*/)}{ my $c = $1 // $2; defined $1 ? '""' : $c =~ s/[^\n]//gr }gse;
  $text{$_} = $t;
} }, @folders) if @folders;
# The names of function types.
my %function;
for (values %text) { $function{$1} = 1 while /\btype\s+(\w+)\s*(?:<[^=]*>)?\s*=\s*(?:<[^()]*>\s*)?\((?:[^()]|\([^()]*\))*\)\s*=>/g }
my $bad = 0;
for my $file (sort keys %text) {
  my $t = $text{$file};
  while ($t =~ /\bas\s+(?:(?:<[^()]*>\s*)?(\(+(?:[^()]|\((?:[^()]|\([^()]*\))*\))*\)\s*=>)|(\w+)\b)/g) {
    my ($written, $name) = ($1, $2);
    next if defined $name && (!$function{$name} || $known{"$file $name"});
    my $line = 1 + (substr($t, 0, $-[0]) =~ tr/\n//);
    print "$file:$line: a cast to a function type: call it as an `any` instead (scripts/function-casts.pl)\n";
    $bad = 1;
  }
}
exit $bad;
