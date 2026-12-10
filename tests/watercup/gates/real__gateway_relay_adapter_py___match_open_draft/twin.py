'''twin for batch262:RelayAdapter._match_open_draft.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'gateway/relay/adapter.py'
    PY_FN = 'RelayAdapter._match_open_draft'
    C_FN = 'cc262_match_draft_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import types as _types, copy as _copy
        _Sub = type('Sub', (mod.RelayAdapter,), {})
        _obj = _Sub.__new__(_Sub)
        import json as _j
        _obj._open_draft_by_chat = {k: 1 for k in (fx.get('open_keys') or [])}
        _logs = []
        class _L:
            def info(self, fmt, *a):
                _logs.append([fmt, *[str(x) for x in a]])
            def __getattr__(self, name):
                return lambda *a, **k: None
        _oL = getattr(mod, 'logger', None)
        mod.logger = _L()
        try:
            _r = _obj._match_open_draft(fx.get('chat_id') or '', _copy.deepcopy(fx.get('metadata')))
            return f"{_r if _r is not None else 'None'}|{_j.dumps(_logs, sort_keys=True)}"
        finally:
            if _oL is not None:
                mod.logger = _oL

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
