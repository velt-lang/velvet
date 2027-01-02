#!/usr/bin/env perl
# scripts/publish/made-up-registry.pl <folder>: for publish-rehearsal-test.sh: answers as a registry does, with what lies in the folder: GET /api/v1/<path> is the file
# <folder>/<path>.answer. Writes its port into <folder>/port, and runs until it is ended.
use strict; use warnings;
use IO::Socket::INET;
my $folder = shift;
my $server = IO::Socket::INET->new(Listen => 5, LocalAddr => '127.0.0.1', ReuseAddr => 1) or die "made-up-registry: $!\n";
open my $port, '>', "$folder/port.part" or die "made-up-registry: $!\n"; print $port $server->sockport; close $port;
rename "$folder/port.part", "$folder/port" or die "made-up-registry: $!\n";
while (my $client = $server->accept) {
  my ($path) = (<$client> // '') =~ m{^GET /api/v1/([\w./-]+) };
  while (defined(my $line = <$client>)) { last if $line =~ /^\r?\n$/ }
  my $body = '';
  my $there = defined $path && open my $in, '<:raw', "$folder/$path.answer";
  if ($there) { local $/; $body = <$in> // '' }
  print $client 'HTTP/1.1 ', ($there ? '200 OK' : '404 Not Found'), "\r\ncontent-length: ", length $body, "\r\nconnection: close\r\n\r\n", $body;
  close $client;
}
