'''twin for batch433:neuter_async_httpx_del.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = 'neuter_async_httpx_del'
    C_FN = 'cc433_neuter_del_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import sys as _sys, types as _types
        if fx.get('patched'):
            _fake = _types.ModuleType('openai._base_client')
            class _W:
                def __del__(self):
                    raise RuntimeError('orig')
            _fake.AsyncHttpxClientWrapper = _W
            _saved = {}
            for _nm in ('openai', 'openai._base_client'):
                _saved[_nm] = _sys.modules.get(_nm)
            _sys.modules['openai._base_client'] = _fake
            try:
                mod.neuter_async_httpx_del()
                _w = _W()
                _w.__del__()
                _sys.modules['openai._base_client'] = _fake
                return 'None'
            finally:
                for _nm, _v in _saved.items():
                    if _v is None:
                        _sys.modules.pop(_nm, None)
                    else:
                        _sys.modules[_nm] = _v
        return 'None'

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
