"""twin for gateway/platforms/base.py:_translate_docker_container_media_path."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_translate_docker_container_media_path"
    C_FN = "gw_translate_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.platforms.docker_media_paths as _dmp
        import tools.terminal_tool as _tt
        saved = (_tt._ensure_terminal_env_bridged, _dmp._default_docker_workspace_host_roots, _dmp._docker_persistent_sandbox_roots, mod._parse_docker_volume_mounts, mod._cache_dir_container_mounts, mod._resolve_path)
        try:
            _tt._ensure_terminal_env_bridged = lambda: None
            _dmp._default_docker_workspace_host_roots = lambda *a, **kw: [Path(p) for p in (fx.get("ws_roots") or [])]
            _dmp._docker_persistent_sandbox_roots = lambda *a, **kw: [Path(p) for p in (fx.get("persist_roots") or [])]
            mod._parse_docker_volume_mounts = lambda: [(Path(h), Path(c)) for h, c in (fx.get("docker") or [])]
            mod._cache_dir_container_mounts = lambda: [(Path(h), Path(c)) for h, c in (fx.get("cache") or [])]
            mod._resolve_path = lambda p, **kw: Path(p)
            r = self._fn(Path(fx.get("candidate") or ""), fx.get("session_key") or "")
            return "none" if r is None else str(r).replace("\\", "/")
        finally:
            (_tt._ensure_terminal_env_bridged, _dmp._default_docker_workspace_host_roots, _dmp._docker_persistent_sandbox_roots, mod._parse_docker_volume_mounts, mod._cache_dir_container_mounts, mod._resolve_path) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
