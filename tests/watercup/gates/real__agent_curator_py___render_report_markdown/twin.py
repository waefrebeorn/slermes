'''twin for batch221:_render_report_markdown.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/curator.py'
    PY_FN = '_render_report_markdown'
    C_FN = 'cc221_render_report_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod._REPORT_SECTIONS
        _secs = []
        for _s in (fx.get('sections') or []):
            _key = _s[0]
            def _make_render(k=_key):
                return lambda entry: _copy.deepcopy((fx.get('render_map') or {}).get(f"{k}:0") or [])
            _secs.append((_s[0], _s[1], _s[2], _make_render(), _s[3], _s[4]))
        mod._REPORT_SECTIONS = _secs
        try:
            return mod._render_report_markdown(_copy.deepcopy(fx.get('p') or {}))
        finally:
            mod._REPORT_SECTIONS = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
