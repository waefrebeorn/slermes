'''twin for batch375:_prepend_pythonpath.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/gateway_windows.py'
    PY_FN = '_prepend_pythonpath'
    C_FN = 'cc375_prepend_pythonpath_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import os as _os, json as _j
        _saved = _os.environ.get('PYTHONPATH')
        if fx.get('existing') is None:
            _os.environ.pop('PYTHONPATH', None)
        else:
            _os.environ['PYTHONPATH'] = fx.get('existing')
        _overlay = {}
        try:
            mod._prepend_pythonpath(_overlay, list(fx.get('entries') or []))
            return _j.dumps(_overlay, sort_keys=True)
        finally:
            if _saved is None:
                _os.environ.pop('PYTHONPATH', None)
            else:
                _os.environ['PYTHONPATH'] = _saved

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
