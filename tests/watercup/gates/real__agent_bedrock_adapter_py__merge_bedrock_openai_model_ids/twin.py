'''twin for batch200:merge_bedrock_openai_model_ids.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'agent/bedrock_adapter.py'
    PY_FN = 'merge_bedrock_openai_model_ids'
    C_FN = 'cc200_merge_model_ids_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        fx = _json.loads(bytes.fromhex(_json.loads(inp)['fx_hex']).decode('utf-8'))
        mod = self._mod
        import copy as _copy, json as _j
        _o1 = mod.BEDROCK_OPENAI_RESPONSES_MODEL_IDS
        mod.BEDROCK_OPENAI_RESPONSES_MODEL_IDS = list(fx.get('extra_ids') or [])
        try:
            return _j.dumps(mod.merge_bedrock_openai_model_ids(_copy.deepcopy(fx.get('model_ids'))), sort_keys=True)
        finally:
            mod.BEDROCK_OPENAI_RESPONSES_MODEL_IDS = _o1

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
