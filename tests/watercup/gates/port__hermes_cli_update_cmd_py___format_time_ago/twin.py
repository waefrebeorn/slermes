'''twin for batch272:_format_time_ago.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_maint.py'
    PY_FN = '_format_time_ago'
    C_FN = 'cc272_time_ago_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types
        import datetime as _dtmod
        _now = _dtmod.datetime.fromisoformat(fx.get('now_iso') or '')
        class _FakeDT(_dtmod.datetime):
            @classmethod
            def now(cls, tz=None):
                return _now
        _saved = _sys.modules.get('datetime')
        _fake = _types.ModuleType('datetime')
        _fake.datetime = _FakeDT
        _fake.timezone = _dtmod.timezone
        _fake.date = _dtmod.date
        _fake.time = _dtmod.time
        _fake.timedelta = _dtmod.timedelta
        _sys.modules['datetime'] = _fake
        try:
            return mod._format_time_ago(fx.get('iso_ts') or '')
        finally:
            if _saved is not None:
                _sys.modules['datetime'] = _saved

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
