'''twin for batch96:_sanitize_messages_surrogates.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/message_sanitization.py'
    PY_FN = '_sanitize_messages_surrogates'
    C_FN = 'ms96_messages_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import copy as _copy
        import json as _j
        from agent.message_sanitization import (
            _sanitize_messages_surrogates as _fs, _sanitize_messages_non_ascii as _fn)
        _f = _fn if fx.get('mode') == 'non_ascii' else _fs
        _doc = _copy.deepcopy(fx.get('messages') or [])
        _found = _f(_doc)
        return f"{_found}|{_j.dumps(_doc, sort_keys=True)}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
