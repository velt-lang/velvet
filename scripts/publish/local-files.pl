#!/usr/bin/env perl
# scripts/publish/local-files.pl <folder> [--registry]: hands out a folder's files to this machine alone, until it is ended: the release that publish-rehearsal.sh takes
# libraries from. Writes its port into <folder>/port. --registry: for publish-rehearsal-test.sh, answers as a registry does: /api/v1/<path> is the file
# <path>.answer.
use strict; use warnings;
use IO::Socket::INET;
my ($folder, $registry) = @ARGV;
$SIG{PIPE} = 'IGNORE'; # (Who asked went away.)
my $server = IO::Socket::INET->new(Listen => 20, LocalAddr => '127.0.0.1', ReuseAddr => 1) or die "local-files: $!\n";
open my $port, '>', "$folder/port.part" or die "local-files: $!\n"; print $port $server->sockport; close $port;
rename "$folder/port.part", "$folder/port" or die "local-files: $!\n";
while (my $client = $server->accept) {
  binmode $client;
  my ($path) = (<$client> // '') =~ m{^GET /([\w./-]+) };
  while (defined(my $line = <$client>)) { last if $line =~ /^\r?\n$/ }
  $path = undef if defined $path && ($path =~ /\.\./ || $registry && $path !~ s{^api/v1/(.*)$}{$1.answer});
  my $body = '';
  my $there = defined $path && -f "$folder/$path" && open my $in, '<:raw', "$folder/$path";
  if ($there) { local $/; $body = <$in> // '' }
  print $client 'HTTP/1.1 ', ($there ? '200 OK' : '404 Not Found'), "\r\ncontent-length: ", length $body, "\r\nconnection: close\r\n\r\n", $body;
  close $client;
}
