# scripts/outside/Blocks.pm: the blocks of code in a page, for parts.pl and publish/first-example.pl, so that both mean the same ones.
package Blocks;
use strict; use warnings;

# What is compiled, and what isn't: commands, and what a program prints.
our @CODE = qw(ts tsx velt); our @REST = qw(sh text);

# blocks(text of a page): each block as { kind, code, line, before (where it begins in the text), n (its number among those that are compiled; 0: it isn't) }. Dies for one of a
# kind that nobody knows, and for one that doesn't end: either would be passed over by everybody.
sub blocks {
  my ($text) = @_; my (@all, $open); my ($line, $at, $n) = (0, 0, 0);
  for my $it (split /^/, $text) {
    $line++;
    if ($open) {
      if ($it =~ /^\s*(`{3,}|~{3,})\s*$/ && $1 =~ /^\Q$open->{fence}\E/) { push @all, $open; undef $open }
      else { $open->{code} .= $it }
    }
    elsif ($it =~ /^[\s>]*(`{3,}|~{3,})\s*([^\s`]*)[^`]*$/) {
      my ($fence, $kind) = ($1, $2);
      grep { $_ eq $kind } @CODE, @REST or die "line $line: a block of \"$kind\", which nobody tries: it is one of @CODE @REST\n";
      $open = { fence => $fence, kind => $kind, code => '', line => $line, before => $at, n => (grep { $_ eq $kind } @CODE) ? ++$n : 0 };
    }
    $at += length $it;
  }
  die "line $open->{line}: a block that doesn't end\n" if $open;
  @all;
}

# The one that is a package's first example: a whole program, which first-example.pl writes and publish-rehearsal.sh builds.
sub example { my ($first) = grep { $_->{kind} =~ /^tsx?$/ } @_; $first }
1;
