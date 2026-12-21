# /usr/bin/env python3 -B

"""
Makes snapshots of the git repository containing the current working directory.

Snapshots are stored as commits to a parallel git branch `work-snapshots` and in the worktree `.work-snapshots`.

Run `ls .work-snapshots/` to check what is being snapshotted.

Snapshots are not sent anywhere, unless you include .git/ or .work-snapshots/ in your solution archive (like `create_archive.sh` does).

You can delete the whole snapshot history with:
```bash
git worktree remove .work-snapshots
git branch --delete --force work-snapshots
```
"""

import fcntl
import os
import shutil
import stat
import subprocess
import sys
from collections.abc import Iterator
from contextlib import contextmanager
from pathlib import Path
from time import time_ns

# Max file size that will be included in the snapshot.
# Heuristic filter to avoid including binaries and large test inputs in the snapshot process.
MAX_BYTES = 50_000

WORKTREE = ".work-snapshots"
BRANCH = "work-snapshots"


def git(directory: Path, *args, **kwargs) -> bytes:
    """Execute a git command."""
    return subprocess.check_output(["git", "-C", directory, *args], **kwargs)


def line_as_path(path: bytes) -> Path:
    return Path(os.fsdecode(path).removesuffix("\n"))


def ensure_worktree(root: Path) -> Path:
    """
    Create or return the existing worktree at `root / WORKTREE`.

    Make sure it is a worktree for the `BRANCH` branch of the repo at `root`.
    """
    worktree = root / WORKTREE
    if worktree.is_symlink():
        raise ValueError(f"Expected a Git worktree at {worktree}")
    if not worktree.exists():
        if git(root, "branch", "--list", BRANCH):
            git(root, "worktree", "add", "--no-checkout", worktree, BRANCH)
        else:
            git(root, "worktree", "add", "--orphan", "-b", BRANCH, worktree)

    common_dir = line_as_path(
        git(root, "rev-parse", "--path-format=absolute", "--git-common-dir")
    )
    worktree_common_dir = line_as_path(
        git(worktree, "rev-parse", "--path-format=absolute", "--git-common-dir")
    )
    if (
        not (worktree / ".git").is_file()
        or worktree_common_dir != common_dir
        or git(worktree, "branch", "--show-current").strip().decode() != BRANCH
    ):
        raise ValueError(f"Expected the {BRANCH} worktree at {worktree}")
    return worktree


def list_files_to_snapshot(
    root: Path, include_untracked: bool = True
) -> Iterator[Path]:
    """
    Enumerate all files to be snapshotted: this includes tracked AND untracked files by default.

    This excludes:
    - Ignored files (.gitignore) and .git.
    - Files larger than MAX_BYTES.
    - Files that are not regular files or symlinks.

    If `include_untracked` is changed to False, files not tracked by Git ("others") are excluded too.
    """
    names = git(
        root,
        "ls-files",
        "-z",
        "--cached",
        *(["--others"] if include_untracked else []),
        "--exclude-standard",
        "--deduplicate",
        "--",
        ".",
        f":(exclude){WORKTREE}",
    )
    for name in names.split(b"\0")[:-1]:
        relative = Path(os.fsdecode(name))
        source = root / relative
        # A formerly tracked directory might now be a symlink.
        if any((root / parent).is_symlink() for parent in relative.parents):
            continue
        try:
            info = source.lstat()
        except (FileNotFoundError, NotADirectoryError):
            continue
        if info.st_size >= MAX_BYTES:
            continue
        if not (stat.S_ISREG(info.st_mode) or stat.S_ISLNK(info.st_mode)):
            continue
        yield relative


def copy_files(root: Path, destination: Path) -> None:
    """Copy files from `root` to `destination`."""
    for relative in list_files_to_snapshot(root):
        target = destination / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(root / relative, target, follow_symlinks=False)


def delete_all_files_except_git(worktree: Path) -> None:
    for path in worktree.iterdir():
         if path.name == ".git":
             continue
         if path.is_dir() and not path.is_symlink():
             shutil.rmtree(path)
         else:
             path.unlink()


def take_snapshot(root: Path) -> None:
    source_branch = git(root, "branch", "--show-current").decode().strip()
    timestamp = time_ns()
    worktree = ensure_worktree(root)

    delete_all_files_except_git(worktree)

    copy_files(root, worktree)

    git(worktree, "add", "--all", "--force", "--", ".")
    if not git(worktree, "diff", "--cached", "--name-only", "-z"):
        print("Snapshot is up to date.")
        return

    git(
        worktree,
        "-c",
        "user.name=Collection Snapshot",
        "-c",
        "user.email=collection-snapshot@localhost",
        "-c",
        "commit.gpgSign=false",
        "commit",
        "--quiet",
        "-m",
        f"Work snapshot at {timestamp}",
        "-m",
        f"({source_branch or 'detached HEAD'})",
    )
    hash = git(worktree, "rev-parse", "--short", "HEAD").decode().strip()
    print(f"Saved snapshot {hash}")


@contextmanager
def exclusive_lock(lock_path: Path):
    with open(lock_path, "w") as lock_file:
        fcntl.flock(lock_file, fcntl.LOCK_EX)
        try:
            yield
        finally:
            fcntl.flock(lock_file, fcntl.LOCK_UN)


def main() -> None:
    try:
        root = line_as_path(git(Path.cwd(), "rev-parse", "--show-toplevel"))
        with exclusive_lock(root / ".snapshot.lock"):
            take_snapshot(root)

    except (OSError, ValueError, subprocess.CalledProcessError) as error:
        sys.exit(f"Snapshot failed: {error}")


if __name__ == "__main__":
    main()
