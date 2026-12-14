#!/usr/bin/env python3
"""Model the slice of `os` that Windows lacks, for twins of posix-only helpers.

WHY THIS EXISTS
    A python reference that guards a branch with `os.getuid()` raises AttributeError on Windows, so the
    branch is unreachable and the gate reports NON-DISCRIMINATING. That is not a C defect -- but it is
    also not a proof, and labelling every such gate STUB_GATE loses the evidence for the half of the
    behaviour that IS testable.

WHAT IT MODELS
    Only the uid/gid accessors, returning 1000 (an ordinary non-root Linux user). Nothing else: no
    filesystem, no systemd, no /proc. The functions in this tree use them in exactly one shape --
    `os.getuid() == 0` (root check) or `f"/run/user/{os.getuid()}"` (a path that does not exist here, so
    the stat-based ownership checks in gateway._runtime_dir_is_ours still answer False and the branch
    leaves os.environ alone).

WHAT IT DOES NOT PROVE
    It does not measure python-on-Linux. It makes a branch REACHABLE so the C port can be compared
    against the reference's answer for that branch. The uid VALUE is not part of the contract of these
    functions except as != 0; a twin using this must say so in its docstring, and a gate that depends on
    root-vs-non-root behaviour must test the shim's documented uid, not an assumed one.

Usage in a twin:
    from posix_shim import install_posix_shim
    install_posix_shim()          # idempotent; no-op where the attributes already exist
"""
from __future__ import annotations

import os

DEFAULT_UID = 1000
_ATTRS = ("getuid", "geteuid", "getgid", "getegid")


def install_posix_shim(uid: int = DEFAULT_UID) -> list[str]:
    """Add the missing uid/gid accessors. Returns the names it had to install."""
    installed: list[str] = []
    for name in _ATTRS:
        if not hasattr(os, name):
            setattr(os, name, (lambda value: (lambda: value))(uid))
            installed.append(name)
    return installed
