#!/usr/bin/env python3
"""oracle_stubkit.py -- stubs that do not turn a renamed upstream name into a dead area.

Oracles install fake modules for the collaborators a reference module imports, so a port can be driven without the whole
runtime. The trouble is that a plain `types.ModuleType` has a FIXED attribute list: the moment upstream renames or adds
a name the reference imports (`is_foreign_startup_conflict`, `async_owner_scope`, `_session_key_namespace`,
`CONTEXT_PRESSURE_REASONS`, `settle_handoff_hold`, ...), `from <module> import <name>` raises ImportError inside the
REFERENCE, the oracle's own harness never reaches a verdict, and the area keeps grading MATCH from an expectation
written before the break. Measured 2026-12-01: 16 areas sat in that state.

Use it like this:

    import oracle_stubkit as kit

    stub = kit.stubber(QUARRY)
    stub("gateway.restart", is_global_startup_conflict=lambda *a, **k: False)

`stubber` records the quarry path so a PermissiveModule can answer a name it was not told about, in this order:

    1. the attribute it was given explicitly (the seam the cases drive),
    2. the REAL attribute from the quarry module of the same name, if that module can be loaded standalone,
    3. noop.

Step 2 matters for constants and pure helpers: `CONTEXT_PRESSURE_REASONS` must be the real frozenset, not a function.
Step 3 keeps an unknown collaborator from being a hard error, and a callable that returns None is a visible behaviour,
not a silent import failure.
"""
from __future__ import annotations

import importlib.util
import sys
import types

noop = lambda *a, **k: None  # noqa: E731


class PermissiveModule(types.ModuleType):
    """A module that never raises AttributeError for a public name."""

    def __init__(self, name: str, real_path: str | None = None):
        super().__init__(name)
        object.__setattr__(self, "_real_path", real_path)
        object.__setattr__(self, "_real_cache", False)

    def _real(self):
        cache = object.__getattribute__(self, "_real_cache")
        if cache is not False:
            return cache
        path = object.__getattribute__(self, "_real_path")
        real = None
        if path:
            try:
                spec = importlib.util.spec_from_file_location("_stubkit_real_" + self.__name__, path)
                mod = importlib.util.module_from_spec(spec)
                sys.modules[spec.name] = mod
                spec.loader.exec_module(mod)
                real = mod
            except Exception:
                real = None
        object.__setattr__(self, "_real_cache", real)
        return real

    def __getattr__(self, name):
        if name.startswith("__"):
            raise AttributeError(name)
        real = self._real()
        if real is not None and hasattr(real, name):
            return getattr(real, name)
        return noop


def stubber(quarry: str, real_paths: dict[str, str] | None = None):
    """Return install(name, **attrs) -> module, with real-path delegation where a path is known."""
    import os

    real_paths = dict(real_paths or {})

    def install(name: str, **attrs):
        rel = real_paths.get(name)
        if rel is None:
            # The module being faked usually has a same-named file in the quarry; try it so constants and pure helpers
            # come from the real source, and fall back silently when it is a package or does not exist.
            guess = name.replace(".", "/") + ".py"
            if os.path.isfile(os.path.join(quarry, guess)):
                rel = guess
        path = None
        if rel:
            path = rel if os.path.isabs(rel) else os.path.join(quarry, rel)
        mod = PermissiveModule(name, path)
        for k, v in attrs.items():
            setattr(mod, k, v)
        sys.modules[name] = mod
        return mod

    install.real_paths = real_paths  # type: ignore[attr-defined]
    return install
