"""twin for gateway/run.py:_session_key_for_source."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_session_key_for_source"
    C_FN = "*gw_session_key_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.session_identity as _si
        import gateway.session_dm_threads as _sdt
        import hermes_cli.profiles as _hp
        R = object.__new__(mod.GatewayRunner)
        if fx.get("store_present"):
            class _Store:
                def _generate_session_key(self, source):
                    if fx.get("store_raises"):
                        raise RuntimeError("boom")
                    return fx.get("store_key_str")
            R.session_store = _Store()
        else:
            R.session_store = None
        R.config = types.SimpleNamespace(multiplex_profiles=bool(fx.get("multiplex")), group_sessions_per_user=True, thread_sessions_per_user=False)
        R._sync_session_db = None
        source = types.SimpleNamespace(profile=fx.get("source_profile"))
        saved = (_si.identity_of, _sdt.dm_thread_key_source, _sdt.telegram_extra_for, _hp.get_active_profile_name, mod.build_session_key)
        cap = {}
        def _build(source2, **kw):
            cap.update(kw)
            return fx.get("fallback_key") or "fallback-key"
        identity = types.SimpleNamespace(session_key_profile=fx.get("identity_profile")) if fx.get("identity_present") else None
        try:
            _si.identity_of = lambda s: identity
            _sdt.dm_thread_key_source = lambda s, extra, db: s
            _sdt.telegram_extra_for = lambda s, cfg: None
            def _active():
                if fx.get("active_raises"):
                    raise RuntimeError("boom")
                return fx.get("active_name")
            _hp.get_active_profile_name = _active
            mod.build_session_key = _build
            r = R._session_key_for_source(source)
            if fx.get("store_present") and not fx.get("store_raises") and fx.get("store_key"):
                return "store"
            prof = cap.get("profile")
            return "fallback|%s|%s" % (prof if prof is not None else "none", r)
        finally:
            (_si.identity_of, _sdt.dm_thread_key_source, _sdt.telegram_extra_for, _hp.get_active_profile_name, mod.build_session_key) = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
