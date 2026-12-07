"""twin for hermes_cli/gateway.py:_reap_unsupervised_gateway_orphans."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_reap_unsupervised_gateway_orphans"
    C_FN = "_reap_unsupervised_gateway_orphans"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        import signal as _sig
        stub = types.ModuleType("gateway.status")
        calls = {"kill": [], "marker": [], "force": []}
        stub._pid_exists = lambda pid: True
        stub.get_process_start_time = lambda pid: 111.0
        stub.write_planned_stop_marker = lambda pid: calls["marker"].append(pid)
        saved_mod = sys.modules.get("gateway.status")
        saved_sup = mod.supports_systemd_services
        saved_win = mod.is_windows
        saved_excl = mod._reaper_exclusion_pids
        saved_find = mod.find_gateway_pids
        saved_owned = mod._reaper_candidate_is_supervisor_owned
        saved_await = mod._await_gateway_exit
        saved_force = mod._force_kill_survivors
        saved_kill = _os.kill
        try:
            sys.modules["gateway.status"] = stub
            mod.supports_systemd_services = lambda: bool(fx.get("supervised"))
            mod.is_windows = lambda: False
            mod._reaper_exclusion_pids = lambda extra: set()
            mod.find_gateway_pids = lambda exclude_pids=None: list(fx.get("orphans") or [])
            mod._reaper_candidate_is_supervisor_owned = lambda pid: False
            mod._await_gateway_exit = lambda orphans, pid_exists=None: list(fx.get("survivors") or [])
            def _fake_force(pids):
                calls["force"].append(list(pids))
            mod._force_kill_survivors = _fake_force
            _os.kill = lambda pid, sig: calls["kill"].append((pid, sig))
            r = self._fn(set(), min_age_s=0.0)
            return "%s|%d|%d|%d" % ("True" if r else "False", len(calls["kill"]), len(calls["marker"]), len(calls["force"]))
        finally:
            if saved_mod is None:
                sys.modules.pop("gateway.status", None)
            else:
                sys.modules["gateway.status"] = saved_mod
            mod.supports_systemd_services = saved_sup
            mod.is_windows = saved_win
            mod._reaper_exclusion_pids = saved_excl
            mod.find_gateway_pids = saved_find
            mod._reaper_candidate_is_supervisor_owned = saved_owned
            mod._await_gateway_exit = saved_await
            mod._force_kill_survivors = saved_force
            _os.kill = saved_kill

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
