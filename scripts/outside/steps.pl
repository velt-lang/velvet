#!/usr/bin/env perl
# scripts/outside/steps.pl <page> <folder of its steps>: that who goes on in the folder of the step before has each step's files in the end. Each line
# that is another one than in the step before is in a block of code of the page, a file that is no longer there is named in the step's part of the
# page, and so is one that isn't text. (That each block is as its file has it is guide.pl's. `tools/` is the trial's own, and so is a test that says so.) Says what is missing and ends with 1.
use strict; use warnings;
my ($page, $steps) = @ARGV;
sub lines { open my $in, '<:raw', shift or return []; my @all = map { s/\r?\n$//r } <$in>; \@all }
sub files { my $at = shift; my @all = `cd '$at' && find . -type f`; map { chomp; s{^\./}{}r } grep { !m{/tools/|/target/} } @all }

# What the page shows of each file, and the words of each step's part.
my (%shown, %words, $file, $in, $step, @block);
for (@{ lines($page) }) {
  if ($in) { if (/^```\s*$/) { $in = 0; push @{ $shown{$file} }, [@block] if $file } else { push @block, $_ } }
  elsif (/^```/) { $in = 1; @block = () }
  elsif (m{^\*\*`\Q$steps\E/([\w./-]+)`\*\*}) { $file = $1 }
  elsif (/^## (\d+)\./) { $step = $1; undef $file }
  elsif (defined $step) { $words{$step} .= "$_\n" }
}
my (@faults, $before);
opendir my $all, $steps or die "steps: no $steps\n";
for my $n (sort { $a <=> $b } grep { /^\d+$/ } readdir $all) {
  my %now = map { $_ => 1 } files("$steps/$n");
  for (defined $before ? files("$steps/$before") : ()) {
    push @faults, "step $n doesn't say that $_ goes" if !$now{$_} && (lines("$steps/$before/$_")->[0] // '') !~ m{^// The trial's own} && index($words{$n} // '', "`$_`") < 0;
  }
  for my $it (sort keys %now) {
    my ($new, $old) = ("$steps/$n/$it", defined $before && -e "$steps/$before/$it" ? "$steps/$before/$it" : '/dev/null');
    if (-B $new) { push @faults, "step $n doesn't name $it" if `cmp '$old' '$new' 2>&1` ne '' && index($words{$n} // '', "`$it`") < 0; next }
    my $text = lines($new); next if ($text->[0] // '') =~ m{^// The trial's own};
    my @seen = (0) x (@$text + 2);
    for my $block (@{ $shown{"$n/$it"} // [] }) {
      for my $from (0 .. @$text - @$block) {
        next if grep { $text->[$from + $_] ne $block->[$_] } 0 .. $#$block;
        $seen[$from + $_ + 1] = 1 for 0 .. $#$block;
      }
    }
    for (`diff '$old' '$new'`) {
      my ($kind, $from, $to) = /^[\d,]+([acd])(\d+)(?:,(\d+))?$/ or next; $to //= $from;
      # (Lines that are gone: one beside them is shown.)
      if ($kind eq 'd') { push @faults, "step $n doesn't show what goes after line $from of $it" if !$seen[$from] && !$seen[$from + 1] }
      else {
        # (Where a part ends with the lines that stood before it, diff takes those for the new ones: the part is moved on by them.)
        while ($to < @$text && !$seen[$from] && $text->[$from - 1] eq $text->[$to]) { $from++; $to++ }
        for my $at ($from .. $to) { push @faults, "step $n doesn't show line $at of $it: $text->[$at - 1]" if !$seen[$at] && $text->[$at - 1] =~ /\S/ }
      }
    }
  }
  $before = $n;
}
if (@faults) { print "steps: $_\n" for @faults; exit 1 }
print "steps: each shows all that it changes\n";
