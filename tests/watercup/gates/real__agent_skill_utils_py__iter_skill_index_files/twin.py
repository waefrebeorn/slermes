'''twin for batch173:iter_skill_index_files.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/skill_utils.py'
    PY_FN = 'iter_skill_index_files'
    C_FN = 'cc173_iter_index_files_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        import json as _j
        import os as _os
        _o1 = _os.walk
        def _walk(top, followlinks=False):
            for _e in _copy.deepcopy(fx.get('walk') or []):
                yield (_e.get('root'), list(_e.get('dirs') or []), list(_e.get('files') or []))
        _os.walk = _walk
        try:
            _r = list(mod.iter_skill_index_files(fx.get('skills_dir'), fx.get('filename') or ''))
            return _j.dumps(sorted(str(p).replace(chr(92), '/') for p in _r), sort_keys=True)
        finally:
            _os.walk = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
