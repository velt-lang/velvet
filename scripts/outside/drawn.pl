#!/usr/bin/env perl
# scripts/outside/drawn.pl <file>: whether there is a window on the screen that Xvfb keeps in the file (a picture as xwd writes it): a tenth of the
# screen isn't black, and there are 16 colours or more, as letters have at their edges. Ends with 1 when not.
use strict; use warnings;
open my $in, '<:raw', shift or exit 1;
local $/; my $all = <$in>;
exit 1 if length $all < 100;
my @head = unpack 'N25', $all;
my ($begin, $high, $bits, $line, $colours) = @head[0, 5, 11, 12, 19];
die "drawn: 32 bits for a pixel are expected, not $bits\n" if $bits != 32;
my %seen; $seen{$_ & 0xffffff}++ for unpack 'V*', substr $all, $begin + 12 * $colours, $high * $line;
my $black = delete $seen{0} // 0; my $lit = 0; $lit += $_ for values %seen;
exit($lit * 10 > $lit + $black && keys %seen >= 16 ? 0 : 1);
