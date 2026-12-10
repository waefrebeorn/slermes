'''twin for batch340:_warn_reclamation_no_op.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/context_compressor.py'
    PY_FN = '_warn_reclamation_no_op'
    C_FN = 'cc340_warn_no_op_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import json as _j
        class _Self(mod.ContextCompressor):
            def _billed_basis_over_threshold(self, current_tokens):
                return bool(fx.get('over_threshold'))
        _self = _Self.__new__(_Self)
        _self._last_reclaim_block_warn = fx.get('prev_warn')
        _self._proactive_prune_rearm_tokens = int(fx.get('rearm') or 0)
        _self.threshold_tokens = int(fx.get('threshold') or 0)
        _self._warn_reclamation_no_op(fx.get('reason') or '', fx.get('current_tokens'), fx.get('before'))
        _k = _self._last_reclaim_block_warn
        _ks = _j.dumps(list(_k), sort_keys=True) if _k is not None else 'None'
        return f"{_ks}|{_j.dumps([] if _ks == _j.dumps(fx.get('prev_warn'), sort_keys=True) else [['warning', fx.get('reason') or '']])}"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
