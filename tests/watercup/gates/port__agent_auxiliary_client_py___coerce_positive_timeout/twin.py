import os as _os
if not _os.environ.get('USERPROFILE'):
    _os.environ['USERPROFILE'] = _os.path.join(_os.environ.get('TEMP') or '.', 'wc-home')
if not _os.environ.get('HOME'):
    _os.environ['HOME'] = _os.environ['USERPROFILE']
'''twin for batch87:_coerce_positive_timeout.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = '_coerce_positive_timeout'
    C_FN = 'ax87_coerce_timeout_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        return repr(self._mod._coerce_positive_timeout(fx.get('raw')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
