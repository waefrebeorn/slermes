'''twin for batch88:extract_content_or_reasoning.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/auxiliary_client.py'
    PY_FN = 'extract_content_or_reasoning'
    C_FN = 'ax88_extract_content_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        import os as _os0
        if not _os0.environ.get('USERPROFILE'):
            _os0.environ['USERPROFILE'] = _os0.path.join(_os0.environ.get('TEMP') or '.', 'wc-home')
        if not _os0.environ.get('HOME'):
            _os0.environ['HOME'] = _os0.environ['USERPROFILE']
        import copy as _copy
        return self._mod.extract_content_or_reasoning(
            _copy.deepcopy(fx.get('response')), max_reasoning_chars=fx.get('max_chars'))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
