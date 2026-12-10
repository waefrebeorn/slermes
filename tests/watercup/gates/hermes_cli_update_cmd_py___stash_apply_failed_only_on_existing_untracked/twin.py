'''twin for batch268:_stash_apply_failed_only_on_existing_untracked.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'hermes_cli/update_cmd_stash.py'
    PY_FN = '_stash_apply_failed_only_on_existing_untracked'
    C_FN = 'cc268_stash_classify_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        return str(mod._stash_apply_failed_only_on_existing_untracked(fx.get('stderr')))

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
