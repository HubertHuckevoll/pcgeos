#!/usr/bin/env perl
# Check the actual stream reader with Watcom and simulated GEOS heap calls.
use strict;
use warnings;
use FindBin;
use File::Temp qw(tempdir);

open my $source, '<:raw', "$FindBin::Bin/../urltext/MemStream.c" or die $!;
local $/;
my $code = <$source>;
$code =~ s/\r\n/\n/g;
$code =~ /(typedef struct \{.*?} MemStreamHeader;)/s
    or die "Missing stream header\n";
my $header = $1;
$code =~ /^(word MemStreamRead\(.*?^})/ms
    or die "Missing stream reader\n";
my $reader = $1;
my $tmp = tempdir('MemStreamXXXXXX', DIR => $FindBin::Bin, CLEANUP => 1);
open my $test, '>', "$tmp/check.c" or die $!;
print $test <<'C';
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef unsigned char byte;
typedef unsigned short word;
typedef unsigned long dword;
typedef word MemHandle;
#define MEM_STREAM_BLOCK_SIZE 8192
C
print $test $header;
print $test <<'C';

static byte header[sizeof(MemStreamHeader) + 12 * sizeof(MemHandle)];
static byte blocks[12][MEM_STREAM_BLOCK_SIZE];
static byte output[24000];
static word locks[13];
static word headerLocks;

static void *MemPLock(MemHandle h)
{
    assert(h == 100 && !headerLocks);
    headerLocks++;
    return header;
}

static void MemUnlockV(MemHandle h)
{
    assert(h == 100 && headerLocks == 1);
    headerLocks--;
}

static void *MemLock(MemHandle h)
{
    assert(h >= 1 && h <= 12 && !locks[h]);
    locks[h]++;
    return blocks[h - 1];
}

static void MemUnlock(MemHandle h)
{
    assert(h >= 1 && h <= 12 && locks[h] == 1);
    locks[h]--;
}

C
print $test $reader;
print $test <<'C';

static byte Pattern(dword pos)
{
    return (byte)((pos * 7 + (pos >> 8)) % 251);
}

static void CheckRead(dword head, dword tail, word offset,
                      word requested, word expected)
{
    MemStreamHeader *streamP;
    word i;

    streamP = (MemStreamHeader *)header;
    streamP->head = head;
    streamP->tail = tail;
    memset(output, 0xfd, sizeof(output));
    assert(MemStreamRead(100, output, requested, offset) == expected);
    for (i = 0; i < expected; i++) {
        assert(output[i] == Pattern(head + offset + i));
    }
    assert(output[expected] == 0xfd);
    assert(streamP->head == head && streamP->tail == tail);
    assert(!headerLocks);
    for (i = 1; i <= 12; i++) {
        assert(!locks[i]);
    }
}

int main(void)
{
    MemStreamHeader *streamP;
    MemHandle *handlesP;
    dword pos;
    word i;

    assert(sizeof(word) == 2 && sizeof(dword) == 4);
    streamP = (MemStreamHeader *)header;
    handlesP = (MemHandle *)(header + sizeof(*streamP));
    streamP->maxBlk = 12;
    for (i = 0; i < 12; i++) {
        handlesP[i] = i + 1;
    }
    for (pos = 0; pos < sizeof(blocks); pos++) {
        blocks[pos / MEM_STREAM_BLOCK_SIZE][pos % MEM_STREAM_BLOCK_SIZE] =
            Pattern(pos);
    }
    CheckRead(0, 90000, 0, 0, 0);
    CheckRead(0, 90000, 8191, 4, 4);
    CheckRead(0, 90000, 8192, 4, 4);
    CheckRead(0, 90000, 8193, 22000, 22000);
    CheckRead(8190, 90000, 9000, 22000, 22000);
    CheckRead(65530, 90000, 10, 22000, 22000);
    CheckRead(70000, 70010, 8, 20, 2);
    CheckRead(70000, 70010, 10, 20, 0);
    CheckRead(70000, 70010, 11, 20, 0);
    CheckRead(0, 0, 0, 20, 0);
    handlesP[1] = 0;
    CheckRead(0, 20000, 0, 10000, 8192);
    puts("MemStreamRead: block offsets, tail bounds and locks passed.");
    return 0;
}
C
close $test or die $!;
system('wcl386', '-q', '-bt=linux', '-zp1', '-w4', '-we', "-i=$ENV{WATCOM}/lh",
       "-fo=$tmp/check.o", "-fe=$tmp/check", "$tmp/check.c") == 0
    or die "Watcom compilation failed\n";
system("$tmp/check") == 0 or die "Stream reader check failed\n";
