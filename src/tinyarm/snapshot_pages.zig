//! Conservative set of main RAM pages that might differ from fresh zeroes.
//! One owner (LoadedImage), shared by value with every CPU and device. Mark
//! before handing out a mutable page pointer, even for a read translation:
//! TLB entries and generated code can reuse that pointer for later stores.
//! Never reset after a save: every TASNAP02 image must be self-contained.
const std = @import("std");
const builtin = @import("builtin");
const opts = @import("cpu_profile_options");

pub const page_size = 4096;
pub const enabled = builtin.target.cpu.arch.isWasm() and @hasDecl(opts, "snapshot_pages") and opts.snapshot_pages;
pub const verify = enabled and opts.snapshot_verify;

pub const Map = struct {
    words: []u32 = &.{},
    len: usize = 0,

    /// The caller must start with zero-filled RAM and mark all initial data.
    pub fn init(allocator: std.mem.Allocator, len: usize) !Map {
        if (len == 0) return .{};
        const words = try allocator.alloc(u32, 1 + (len - 1) / (page_size * 32));
        @memset(words, 0);
        return .{ .words = words, .len = len };
    }

    pub fn deinit(self: Map, allocator: std.mem.Allocator) void {
        if (self.words.len != 0) allocator.free(self.words);
    }

    inline fn mask(page: usize) u32 {
        return @as(u32, 1) << @as(u5, @truncate(page));
    }

    inline fn set(self: Map, page: usize) void {
        const word = &self.words[page >> 5];
        const bit = mask(page);
        if (@atomicLoad(u32, word, .monotonic) & bit == 0) {
            _ = @atomicRmw(u32, word, .Or, bit, .monotonic);
        }
    }

    pub inline fn mark(self: Map, start: usize, size: usize) void {
        if (self.len == 0 or size == 0) return;
        std.debug.assert(start < self.len and size <= self.len - start);
        const first = start / page_size;
        const last = (start + (size - 1)) / page_size;
        self.set(first);
        if (first != last) self.markTail(first + 1, last);
    }

    fn markTail(self: Map, first: usize, last: usize) void {
        for (first..last + 1) |page| self.set(page);
    }

    /// Called at the SMP pause barrier. No map means the old full scan.
    pub inline fn candidate(self: Map, offset: usize) bool {
        if (self.len == 0) return true;
        const page = offset / page_size;
        return @atomicLoad(u32, &self.words[page >> 5], .monotonic) & mask(page) != 0;
    }
};

test "snapshot map handles word crossings, repeated writes, zero length and high offsets" {
    const size: usize = 2560 * 1024 * 1024;
    const m = try Map.init(std.testing.allocator, size);
    defer m.deinit(std.testing.allocator);
    try std.testing.expectEqual(@as(usize, 80 * 1024), m.words.len * 4);
    const boundary: usize = 1 << 31;
    m.mark(boundary - 1, page_size + 2);
    m.mark(boundary, 1);
    m.mark(size, 0);
    m.mark(size - 1, 1);
    try std.testing.expect(!m.candidate(0));
    try std.testing.expect(!m.candidate(boundary - page_size - 1));
    try std.testing.expect(m.candidate(boundary - 1));
    try std.testing.expect(m.candidate(boundary));
    try std.testing.expect(m.candidate(boundary + page_size));
    try std.testing.expect(!m.candidate(boundary + 2 * page_size));
    try std.testing.expect(m.candidate(size - 1));
}
