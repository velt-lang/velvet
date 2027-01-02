#!/usr/bin/env perl
# scripts/outside/steps.pl <page> <folder of its steps> [the folder that the first one goes on in]: that who goes on in the folder of the step before has each step's files in the end. Each line
# that is another one than in the step before is in a block of code of the page, a file that is no longer there is named in the step's part of the
# page, and so is one that isn't text. A file that the step's part leads to, `[…](../<the file>)`, is taken from there whole. (That each block is as its file has it is guide.pl's. `tools/` is the trial's own, and so is a test that says so.) Says what is missing and ends with 1.
use strict; use warnings;
my ($page, $steps, $first) = @ARGV;
sub lines { open my $in, '<:raw', shift or return []; my @all = map { s/\r?\n$//r } <$in>; \@all }
# What a command says, line by line. One that fails, or says more than `$most` by its exit code, hasn't compared anything: then nobody knows, and this ends.
sub said {
  my ($most, @command) = @_;
  open my $out, '-|', @command or die "steps: can't run $command[0]: $!\n";
  my @all = <$out>;
  close $out; my $code = $?;
  my $ended = $code & 127 ? 'signal ' . ($code & 127) : $code >> 8;
  if ($code & 127 || $ended > $most) { print STDERR "steps: `@command` ended with $ended, so nothing is known\n"; exit 2 }
  @all;
}
# Whether two files differ.
sub other { my ($old, $new) = @_; open my $x, '<:raw', $old or die "steps: no $old\n"; open my $y, '<:raw', $new or die "steps: no $new\n"; local $/; (<$x> // '') ne (<$y> // '') }
sub files { my $at = shift; my @all = said(0, 'find', $at, '-type', 'f'); map { chomp; s{^\Q$at\E/}{}r } grep { !m{/tools/|/target/} } @all }

# What the page shows of each file, and the words of each step's part.
my (%shown, %words, $file, $in, $step, @block);
for (@{ lines($page) }) {
  if ($in) { if (/^```\s*$/) { $in = 0; push @{ $shown{$file} }, [@block] if $file } else { push @block, $_ } }
  elsif (/^```/) { $in = 1; @block = () }
  elsif (m{^\*\*`\Q$steps\E/([\w./-]+)`\*\*}) { $file = $1 }
  elsif (/^## (\d+)\./) { $step = $1; undef $file }
  elsif (defined $step) { $words{$step} .= "$_\n" }
}
my @faults; my $before = $first;
opendir my $all, $steps or die "steps: no $steps\n";
for my $n (sort { $a <=> $b } grep { /^\d+$/ } readdir $all) {
  my %now = map { $_ => 1 } files("$steps/$n");
  for (defined $before ? files($before) : ()) {
    push @faults, "step $n doesn't say that $_ goes" if !$now{$_} && (lines("$before/$_")->[0] // '') !~ m{^// The trial's own} && index($words{$n} // '', "`$_`") < 0;
  }
  for my $it (sort keys %now) {
    my ($new, $old) = ("$steps/$n/$it", defined $before && -e "$before/$it" ? "$before/$it" : '/dev/null');
    if (-B $new) { push @faults, "step $n doesn't name $it" if other($old, $new) && index($words{$n} // '', "`$it`") < 0; next }
    next if index($words{$n} // '', "](../$new)") >= 0;
    my $text = lines($new); next if grep { m{^// The trial's own} } grep { defined } @$text[0, 1];
    my @seen = (0) x (@$text + 2);
    for my $block (@{ $shown{"$n/$it"} // [] }) {
      for my $from (0 .. @$text - @$block) {
        next if grep { $text->[$from + $_] ne $block->[$_] } 0 .. $#$block;
        $seen[$from + $_ + 1] = 1 for 0 .. $#$block;
      }
    }
    for (said(1, 'diff', $old, $new)) {
      my ($kind, $from, $to) = /^[\d,]+([acd])(\d+)(?:,(\d+))?$/ or next; $to //= $from;
      # (Lines that are gone: one beside them is shown.)
      if ($kind eq 'd') {
        my ($up, $down) = ($from, $from + 1);
        $up-- while $up > 0 && $text->[$up - 1] !~ /\S/;
        $down++ while $down <= @$text && $text->[$down - 1] !~ /\S/;
        push @faults, "step $n doesn't show what goes after line $from of $it" if !$seen[$up] && !$seen[$down];
      }
      else { for my $at ($from .. $to) { push @faults, "step $n doesn't show line $at of $it: $text->[$at - 1]" if !$seen[$at] && $text->[$at - 1] =~ /\S/ } }
    }
  }
  $before = "$steps/$n";
}
if (@faults) { print "steps: $_\n" for @faults; exit 1 }
print "steps: each shows all that it changes\n";
