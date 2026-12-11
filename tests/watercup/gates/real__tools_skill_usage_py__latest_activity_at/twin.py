'''twin for batch407:latest_activity_at.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/skill_usage.py'
    PY_FN = 'latest_activity_at'
    C_FN = 'cc407_latest_activity_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        from datetime import datetime, timezone
        _o1 = getattr(mod, '_parse_iso_timestamp', None)
        _eps = fx.get('epochs') or {}
        if _o1 is not None:
            def _parse(v):
                for _k, _e in _eps.items():
                    if _e is not None and (fx.get('record') or {}).get(_k) == v:
                        return datetime.fromtimestamp(float(_e), tz=timezone.utc)
                return None
            mod._parse_iso_timestamp = _parse
        try:
            _r = mod.latest_activity_at(_copy.deepcopy(fx.get('record') or {}))
            return _r if _r is not None else 'None'
        finally:
            if _o1 is not None:
                mod._parse_iso_timestamp = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
