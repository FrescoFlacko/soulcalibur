#!/usr/bin/env python3
"""Symlink-proof, identity-checked directory removal.

Every path component is opened with O_NOFOLLOW relative to its parent's fd, so a
symlink anywhere in the path (or swapped in later) is refused rather than followed.
The target directory's (st_dev, st_ino) must equal the identity recorded earlier;
entries are removed through directory fds (unlink/rmdir with dir_fd), never by
re-resolving a path string, and the final rmdir re-checks the name still refers
to the same inode.
"""
import os
from pathlib import Path
import stat

DIR_FLAGS = os.O_RDONLY | os.O_DIRECTORY | os.O_NOFOLLOW | getattr(os, 'O_CLOEXEC', 0)


class UnsafePath(ValueError):
    pass


def open_dir(path):
    """fd of an absolute directory path, refusing symlinks in any component."""
    path = Path(path)
    if not path.is_absolute() or '..' in path.parts:
        raise UnsafePath('not a normalized absolute path: '+str(path))
    fd = os.open('/', DIR_FLAGS)
    try:
        for part in path.parts[1:]:
            try:
                nfd = os.open(part, DIR_FLAGS, dir_fd=fd)
            except OSError as exc:
                raise UnsafePath('cannot open %s without following links: %s' % (path, exc)) from None
            os.close(fd)
            fd = nfd
        return fd
    except BaseException:
        os.close(fd)
        raise


def identity(path):
    """(dev, ino) of a directory reached without following any symlink."""
    fd = open_dir(path)
    try:
        st = os.fstat(fd)
        return st.st_dev, st.st_ino
    finally:
        os.close(fd)


def _empty(fd, counts):
    for entry in list(os.scandir(fd)):
        st = entry.stat(follow_symlinks=False)
        if stat.S_ISDIR(st.st_mode):
            child = os.open(entry.name, DIR_FLAGS, dir_fd=fd)
            try:
                if not st.st_mode & stat.S_IWUSR:
                    os.fchmod(child, st.st_mode | stat.S_IWUSR | stat.S_IXUSR)
                _empty(child, counts)
            finally:
                os.close(child)
            os.rmdir(entry.name, dir_fd=fd)
            counts['dirs'] += 1
            counts['freed_bytes'] += st.st_blocks * 512
        else:
            os.unlink(entry.name, dir_fd=fd)
            counts['files'] += 1
            if st.st_nlink <= 1:
                counts['freed_bytes'] += st.st_blocks * 512
            else:
                counts['shared_links'] += 1


def remove_dir(path, expect_identity=None):
    """Remove the directory tree at path. Returns counters.

    expect_identity: (dev, ino) recorded when the deletion was planned; a mismatch
    (directory replaced, renamed over, or a symlink swapped in) refuses the removal."""
    path = Path(path)
    parent = open_dir(path.parent)
    try:
        try:
            fd = os.open(path.name, DIR_FLAGS, dir_fd=parent)
        except OSError as exc:
            raise UnsafePath('refusing %s: %s' % (path, exc)) from None
        try:
            st = os.fstat(fd)
            if expect_identity is not None and (st.st_dev, st.st_ino) != tuple(expect_identity):
                raise UnsafePath('identity changed for %s (planned %s, now %s)' % (
                    path, tuple(expect_identity), (st.st_dev, st.st_ino)))
            if not st.st_mode & stat.S_IWUSR:
                os.fchmod(fd, st.st_mode | stat.S_IWUSR | stat.S_IXUSR)
            counts = dict(files=0, dirs=0, shared_links=0, freed_bytes=0)
            _empty(fd, counts)
        finally:
            os.close(fd)
        now = os.stat(path.name, dir_fd=parent, follow_symlinks=False)
        if not stat.S_ISDIR(now.st_mode) or (now.st_dev, now.st_ino) != (st.st_dev, st.st_ino):
            raise UnsafePath('name %s was swapped during removal; left in place' % path)
        os.rmdir(path.name, dir_fd=parent)
        counts['dirs'] += 1
        counts['freed_bytes'] += st.st_blocks * 512
        return counts
    finally:
        os.close(parent)
