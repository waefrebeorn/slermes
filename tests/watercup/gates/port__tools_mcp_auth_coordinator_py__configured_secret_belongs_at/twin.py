"""twin for tools/mcp/auth/coordinator.py:configured_secret_belongs_at
 (thin: shared runtime, cross-OS)."""
import json as _json
import os
import tempfile

from watercup_twin_runtime import TwinBase


def make_storage(binding, evidence, cid="cid"):
    """Real HermesTokenStorage with the binding/evidence recorded, as the py helper sees it."""
    from tools.mcp.auth.storage import HermesTokenStorage

    home = tempfile.mkdtemp(prefix="ca-store-")
    st = HermesTokenStorage("srv", hermes_home=home)
    path = st._client_binding_path()
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if binding:
        with open(path, "w", encoding="utf-8") as fh:
            _json.dump({"client_id": cid, "issuer": binding}, fh)
    elif evidence:
        with open(path, "w", encoding="utf-8") as fh:
            _json.dump({"client_id": cid, "evidence": evidence}, fh)
    return st


class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/auth/coordinator.py"
    PY_FN = "configured_secret_belongs_at"
    C_FN = "ca_configured_secret_belongs_at_json"

    def call(self, inp, inputs, idx=0):
        fx = _json.loads(inp)
        st = make_storage(fx.get("binding"), fx.get("evidence"))
        return self._mod.configured_secret_belongs_at(
            st, "cid", fx["issuer"], label=(fx["label_known"], fx.get("label_server")))

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run