# A refusal belongs to this file and must say why. Ignore warnings and the
# printed source (which itself contains the expected diagnostic).
use strict;
use warnings;
use JSON::PP qw(decode_json);

my ($source, $report) = @ARGV;
open my $in, '<', $source or die "$source: $!";
my @why = map { m{^// refused: (.+?)\s*$} ? ($1) : () } <$in>;
die "$source: expected one refusal\n" unless @why == 1;
open my $out, '<:raw', $report or die "$report: $!";
my $result = decode_json(do { local $/; <$out> });
my @errors = grep { lc($_->{severity}) eq 'error' } @{$result->{diagnostics}};
die "$source: missing diagnostics\n" unless @errors && @errors == $result->{errors};
my ($name) = $source =~ m{([^/]+)$};
for my $error (@errors) {
    my $file = $error->{location}{file} // '';
    my $message = $error->{message};
    die "$source: expected $why[0], got $file: $message\n"
      unless $file =~ m{(?:^|[/\\])\Q$name\E$} && $message =~ /$why[0]/;
}
