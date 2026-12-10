'''twin for batch378:_fallback_chain_phrase.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'cron/scheduler.py'
    PY_FN = '_fallback_chain_phrase'
    C_FN = 'cc378_fallback_phrase_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy
        _o1 = getattr(mod, '_job_route_pinned', None)
        _o2 = getattr(mod, 'load_config', None)
        _o3 = getattr(mod, 'get_fallback_chain', None)
        if _o1 is not None:
            mod._job_route_pinned = lambda job: bool(fx.get('pinned'))
        if _o2 is not None:
            def _load():
                if fx.get('cfg_raises'):
                    raise RuntimeError('x')
                return {}
            mod.load_config = _load
        if _o3 is not None:
            mod.get_fallback_chain = lambda cfg: [1] if fx.get('chain_nonempty') else []
        try:
            return mod._fallback_chain_phrase(_copy.deepcopy(fx.get('job')))
        finally:
            if _o1 is not None:
                mod._job_route_pinned = _o1
            if _o2 is not None:
                mod.load_config = _o2
            if _o3 is not None:
                mod.get_fallback_chain = _o3

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
