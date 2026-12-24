#!/usr/bin/env python3
"""
Create a formatted MINF filesystem disk image for block unit 0 [supplied, HW7].

On-disk layout (512-byte blocks, little-endian):
  Block 0:            struct fs_superblock (magic = 0x4d494e46 "MINF")
  bitmap_start..:     free-block bitmap (1 bit per block, LSB-first, 1 = used)
  inode_start..:      inode table (64 bytes per inode, 8 per block; inode 1 = "/")
  data_start..:       data blocks (block data_start holds "/" with "." and "..")

Usage:
  python3 scripts/mkfs.py build/fs.img [--blocks 1024] [--inodes 64]
"""

from __future__ import annotations

import argparse
import math
import pathlib
import struct
import sys

FS_BLOCK_SIZE = 512
FS_MAGIC = 0x4D494E46  # "MINF"
FS_NAME_MAX = 28
FS_DIRECT_BLOCKS = 12
FS_ROOT_INODE = 1
S_IFREG = 1
S_IFDIR = 2
INODE_SIZE = 64
DIRENT_SIZE = 32


def pack_superblock(
    block_count: int,
    inode_count: int,
    bitmap_start: int,
    inode_start: int,
    data_start: int,
) -> bytes:
    return struct.pack(
        "<6I",
        FS_MAGIC,
        block_count,
        inode_count,
        bitmap_start,
        inode_start,
        data_start,
    )


def pack_inode(
    ftype: int,
    size: int,
    direct: list[int],
    indirect: int = 0,
) -> bytes:
    padded = (direct + [0] * FS_DIRECT_BLOCKS)[:FS_DIRECT_BLOCKS]
    return struct.pack("<2I12I2I", ftype, size, *padded, indirect, 0)


def pack_dirent(inode: int, name: str) -> bytes:
    raw = name.encode("ascii")
    if len(raw) >= FS_NAME_MAX:
        raise ValueError(f"entry name too long: {name!r}")
    return struct.pack(f"<I{FS_NAME_MAX}s", inode, raw + b"\x00" * (FS_NAME_MAX - len(raw)))


def format_image(block_count: int, inode_count: int) -> bytearray:
    if block_count < 32:
        raise ValueError("block_count must be >= 32")
    if inode_count < 8 or inode_count % 8 != 0:
        raise ValueError("inode_count must be a multiple of 8 (>= 8)")

    bitmap_start = 1
    bitmap_blocks = math.ceil(block_count / (FS_BLOCK_SIZE * 8))
    inode_start = bitmap_start + bitmap_blocks
    inode_blocks = inode_count // (FS_BLOCK_SIZE // INODE_SIZE)
    data_start = inode_start + inode_blocks
    if data_start + 1 >= block_count:
        raise ValueError("not enough blocks for filesystem metadata and root directory")

    img = bytearray(block_count * FS_BLOCK_SIZE)

    # Block 0: superblock.
    sb = pack_superblock(block_count, inode_count, bitmap_start, inode_start, data_start)
    img[0 : len(sb)] = sb

    # Mark blocks 0..data_start (inclusive: metadata + root directory block) used.
    root_data_block = data_start
    for blk in range(0, root_data_block + 1):
        byte_off = bitmap_start * FS_BLOCK_SIZE + (blk // 8)
        img[byte_off] |= 1 << (blk % 8)

    # Inode 1: root directory ("/") containing "." and "..".
    root_inode = pack_inode(S_IFDIR, 2 * DIRENT_SIZE, [root_data_block])
    root_inode_off = inode_start * FS_BLOCK_SIZE + FS_ROOT_INODE * INODE_SIZE
    img[root_inode_off : root_inode_off + INODE_SIZE] = root_inode

    # Root directory data block.
    dir_off = root_data_block * FS_BLOCK_SIZE
    e_dot = pack_dirent(FS_ROOT_INODE, ".")
    e_dotdot = pack_dirent(FS_ROOT_INODE, "..")
    img[dir_off : dir_off + DIRENT_SIZE] = e_dot
    img[dir_off + DIRENT_SIZE : dir_off + 2 * DIRENT_SIZE] = e_dotdot

    return img


def main() -> int:
    parser = argparse.ArgumentParser(description="Create a formatted MINF disk image.")
    parser.add_argument("output", type=pathlib.Path, help="Output image path")
    parser.add_argument("--blocks", type=int, default=1024, help="Total 512-byte blocks (default: 1024 = 512 KiB)")
    parser.add_argument("--inodes", type=int, default=64, help="Total inodes (default: 64)")
    args = parser.parse_args()

    img = format_image(args.blocks, args.inodes)
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_bytes(img)
    return 0


if __name__ == "__main__":
    sys.exit(main())
