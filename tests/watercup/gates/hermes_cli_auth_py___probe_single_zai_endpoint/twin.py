'''twin for batch59:_probe_single_zai_endpoint.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/auth_zai_kimi.py'
    PY_FN = '_probe_single_zai_endpoint'
    C_FN = 'auth59_probe_single_zai_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _seq = _copy.deepcopy(fx.get('responses') or [])
        _st = {'i': 0}
        def _post(url, headers=None, json=None, timeout=None):
            _r = _seq[_st['i']]
            _st['i'] += 1
            if _r.get('raise'):
                raise RuntimeError('boom')
            class _Resp:
                status_code = _r.get('status_code') or 0
                def json(self_inner):
                    if _r.get('not_json'):
                        raise ValueError('no json')
                    return {"error": {"code": _r.get('error_code')}}
            return _Resp()
        _op = mod.httpx.post
        mod.httpx.post = _post
        try:
            _winner, _transient = mod._probe_single_zai_endpoint(fx.get('api_key') or '', (fx.get('ep_id') or '', fx.get('base_url') or '', fx.get('models') or [], fx.get('label') or ''), 8.0)
        finally:
            mod.httpx.post = _op
        if _winner is not None:
            return f"{_winner['id']}|{_winner['base_url']}|{_winner['model']}|{_winner['label']}|{_transient}"
        return f"None|{_transient}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
