'''twin for gateway/status_phrases.py:choose_status_phrase.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/status_phrases.py'
    PY_FN = 'choose_status_phrase'
    C_FN = 'sp78_choose_phrase_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        from types import SimpleNamespace as _NS
        _recent = fx.get('recent')
        _recent_list = list(_recent) if isinstance(_recent, list) else None
        _rng = _NS(choice=lambda seq: seq[int(fx.get('pick') or 0) % len(seq)])
        _phrase = mod.choose_status_phrase(fx.get('kind'), recent=_recent_list, rng=_rng, catalog=fx.get('catalog'))
        import json as _j4
        _after = _j4.dumps(_recent_list) if _recent_list is not None else "null"
        return f"{_phrase}|{_after}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
