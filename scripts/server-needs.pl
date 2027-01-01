#!/usr/bin/env perl
# scripts/server-needs.pl [folder]: whether what a server's program takes in stays free of proxies, and of the comparing of objects that are changed in place
# (packages/reactive/src/object.velt, contents.velt): a server needs neither. It follows the imports from what a server imports, and says by which
# way one is reached. `folder`: another repository than this one. It builds nothing.
use strict; use warnings;
use File::Basename 'dirname';
my $root = @ARGV ? shift : dirname($0) . '/..';
chdir $root or die "server-needs: no folder $root\n";
# (velvet/web too: `browser` doesn't hold there, so its imports with a # have their second half.)
my @begins = grep { -d "packages/$_" } qw(core web-html web-ssr web router session rpc);
my @never = qw(packages/reactive/src/object.velt packages/reactive/src/contents.velt);

sub text { my ($file) = @_; open my $in, '<:raw', $file or die "server-needs: can't read $file: $!\n"; local $/; my $t = <$in>; $t =~ s/\r//g; $t }
# Its code: comments are blanked, texts stay (an import's address is one).
sub code { my $t = text(shift); $t =~ s{("(?:[^"\\\n]|\\.)*"|`(?:[^`\\]|\\.)*`)|//[^\n]*|/\*.*?\*/}{$1 // ' '}ges; $t }

my %folder; # a package's name => its folder
for my $file (glob 'packages/*/package.velt') { text($file) =~ /^  name: "(.+?)",/m and $folder{$1} = dirname($file) }

# The file that `what`, imported in `from`, is; '' for one of Velt's own.
sub file {
  my ($from, $what) = @_;
  my $path;
  if ($what =~ /^\./) { $path = dirname($from) . "/$what" }
  elsif ($what =~ /^#/) {
    my ($pkg) = $from =~ m{^(packages/[^/]+)/};
    text("$pkg/package.velt") =~ /"\Q$what\E": \{[^}]*default: "\.\/([^"]+)"/ or die "server-needs: $pkg/package.velt has no $what with a default\n";
    $path = "$pkg/$1";
  } else {
    my ($name) = sort { length $b <=> length $a } grep { $what eq $_ || index($what, "$_/") == 0 } keys %folder;
    return '' unless defined $name;
    my $rest = substr $what, length $name;
    $path = "$folder{$name}/src" . ($rest eq '' ? '/lib' : $rest);
  }
  1 while $path =~ s{/\./}{/} || $path =~ s{/[^/.][^/]*/\.\./}{/};
  for ($path, "$path.velt", "$path.tsx", "$path/index.velt", "$path/index.tsx") { return $_ if -f }
  die "server-needs: $from imports $what, and there is no $path\n";
}

my (%by, @next);
for my $p (@begins) { my ($lib) = grep { -f } map { "packages/$p/src/lib.$_" } qw(velt tsx) or next; $by{$lib} = ''; push @next, $lib }
my $bad = 0;
while (defined(my $at = shift @next)) {
  my $code = code($at);
  if ($code =~ /\bnew\s+Proxy\b/ || grep { $_ eq $at } @never) {
    my ($way, $n) = ($at, $at);
    $way = "$n -> $way" while ($n = $by{$n}) ne '';
    print "$at: a server's program takes it in, and needs neither a proxy nor the comparing of objects: $way\n";
    $bad = 1;
    next;
  }
  # (What is imported or exported as a type alone isn't in the program.)
  while ($code =~ /\b(?:import|export)\s+(?!type\b)(?:[\w\s{},*]*?\bfrom\s*)?"([^"]+)"/g) {
    my $to = file($at, $1);
    next if $to eq '' || exists $by{$to};
    $by{$to} = $at;
    push @next, $to;
  }
}
exit $bad;
