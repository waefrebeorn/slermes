'''twin for batch337:_demote_stale_tail_tools.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_demote_stale_tail_tools'
    C_FN = 'cc337_demote_tail_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = getattr(mod, 'demote_stale_tail_tools', None)
        def _fake(messages, tail_start, session_id):
            return _copy.deepcopy(fx.get('demoted_result')), int(fx.get('demoted') or 0)
        if _o1 is not None:
            mod.demote_stale_tail_tools = _fake
        class _Self(mod.ContextCompressor):
            pass
        _self = _Self.__new__(_Self)
        _self._session_id = fx.get('session_id') or ''
        _self.quiet_mode = True
        try:
            _r = _self._demote_stale_tail_tools(_copy.deepcopy(fx.get('messages') or []), int(fx.get('tail_start') or 0))
            return f"{_j.dumps(_r, sort_keys=True)}|{int(fx.get('demoted') or 0)}"
        finally:
            if _o1 is not None:
                mod.demote_stale_tail_tools = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
