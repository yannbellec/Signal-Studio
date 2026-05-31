# Signal Studio Card Contract v1

This document defines the **immutable** plugin contract for BUILDER cards (built-in and third-party).

## Versioning

- `contract_version` in `card_io.json` — runtime I/O contract (currently `1`)
- `schema_version` in `card.json` — manifest schema (currently `1`)
- `bridge_version` in `card.json` → `ui` — editor/GUI bridge (currently `1`)
- Breaking changes require a new contract version; v1 remains supported in parallel.

## Invocation

```bash
python -u run.py <work_dir_abs>
```

The core writes `work_dir/card_io.json` before spawn. The script must write `work_dir/result.json` on exit.

## card_io.json (input)

```json
{
  "contract_version": 1,
  "card_id": "signalstudio.label_extractor",
  "node_id": 4,
  "params": {},
  "recording": { "index": 0, "pooled": false, "pool_node_id": -1 },
  "paths": {
    "pipeline_dir": "/abs/path/to/builder_reject/rec_0",
    "work_dir": "/abs/path/to/ml_node_4",
    "epochs_dir": "/abs/path/to/builder_reject/rec_0"
  },
  "upstream": {
    "data": { "manifest": null, "port": 0 },
    "target": { "manifest": null, "port": 0 },
    "model": { "manifest": null }
  },
  "legacy": {
    "step": "label_extractor",
    "meta_path": "/abs/path/to/meta.json"
  }
}
```

`legacy` is present during migration so wrappers can delegate to `ml_pipeline_run.py` / `*_run.py`.

## result.json (output, required)

```json
{
  "ok": true,
  "summary": "Human-readable one-line summary",
  "counters": { "n_samples": 87, "n_features": 64 },
  "manifest": "artifact_manifest.json",
  "warning": null
}
```

On failure: `"ok": false`, `"error": "message"`, optional `"trace"`.

## artifact_manifest.json

Emitted when a card produces pipeline outputs. `kind` must be from the registry:

`target_vector`, `data_matrix`, `covariance_stack`, `filter_bank`, `split`, `scaled_split`, `model`, `tensor3d`, `tensor4d`, `xdawn_epochs`, `graph_adjacency`, `monitor_output`

## card.json manifest (summary)

See `Resources/cards/` for built-in examples. Required fields:

- `schema_version`, `id`, `display_name`, `version`, `category`
- `execution`: `{ "kind": "python"|"native_cpp"|"monitor", "entry": "run.py", "timeout_sec": 600 }`
- `run`: `{ "phase": "ml_pipeline", "topological": true, "requires_epochs_bundle": true }`
- `ports`, `params`, optional `connection_rules`, `artifacts`
- **Reserved v1 blocks** (always present in published manifests; core may ignore until feature ships):
  - `ui` — editor/GUI (see below)
  - `license` — commercial gate (see below)
  - `author` — `{ "name", "contact", "url" }`
  - `marketplace` — `{ "listing_id", "url", "tier" }` where `tier` is `builtin` | `free` | `paid`

These fields are part of schema v1 so third-party manifests never need a breaking `schema_version` bump.

## Params binding (frozen v1)

All param I/O uses **manifest `params[].key` as the sole identifier**:

| Layer | Format |
|-------|--------|
| `node.paramsJson` | JSON object keyed by param key |
| `card_io.json` → `params` | Same keys as manifest |
| Editor bridge (`ui.params_binding`) | `"by_key"` only — never index or declaration order |
| JUCE generic rows / WebView | Read/write by key via `CardParamStore` |

Swapping JUCE generic for a WebView skin does not change automation, save/load, or Run I/O.

## Editor contract (`ui` block)

The manifest is the **source of truth** for params. The HTML skin only reads/writes declared keys via the bridge.

```json
"ui": {
  "kind": "juce_generic",
  "bridge_version": 1,
  "params_binding": "by_key"
}
```

Premium / third-party skins:

```json
"ui": {
  "kind": "webview",
  "entry": "panel.html",
  "bridge_version": 1,
  "params_binding": "by_key",
  "panel_height_px": 180
}
```

| Field | Values |
|-------|--------|
| `kind` | `juce_generic` (built-in fallback) \| `webview` (premium skin) |
| `entry` | HTML file inside the card package (webview only) |
| `bridge_version` | Editor bridge version (currently `1`) |
| `params_binding` | `by_key` only in v1 |
| `panel_height_px` | Canvas body height for webview cards (optional, default 180) |

### Versioning (editor vs execution)

- `contract_version` in `card_io.json` — runtime I/O (execution)
- `bridge_version` in `ui` — WebView ↔ core editor bridge
- Both are frozen independently; bump one without breaking the other when possible.

### Bridge rules (v1)

**WebView → core** (native events):

- `ssCardReady` — panel loaded; core pushes full state
- `ssCardSetParam` — `{ "bridge_version": 1, "key": "<manifest key>", "value": <json> }`

**Core → WebView** (via `card_bridge.js`):

- `type: "state"` — `params`, `schema`, `render` (run status, meters)
- `type: "render"` — partial render update only

**Forbidden:** filesystem access outside the card package, arbitrary core eval, undeclared param keys.

Both `juce_generic` and `webview` write the same `node.paramsJson`. Automation, `.sbuilder` save/load, and `card_io.json` are unchanged by skin choice.

Shared JS SDK: `Resources/CardEditor/card_bridge.js` → `window.__signalStudioCardEditor`.

## License gate (`license` block)

Execution hook in `CardRunner`: `LicenseValidator::isAllowed(card_id)`.

**Beta:** always returns `true` (`kEnforceLicenses = false`). Cards load on canvas regardless; no billing block during beta.

When marketplace billing ships, flip `kEnforceLicenses` — same hook, no architecture change.

```json
"license": {
  "required": false,
  "product_id": ""
}
```

| Field | Meaning |
|-------|---------|
| `required` | When `true` (post-beta), Run requires a valid token for `product_id` |
| `product_id` | Stable SKU / product identifier for the marketplace |

### Token format (v1, Ed25519 — implementation ready, enforcement deferred)

Tokens are JSON files in `{AppSupport}/Signal Studio/licenses/{product_id}.json`:

```json
{
  "token_version": 1,
  "product_id": "com.vendor.my_premium_card",
  "license_id": "uuid-or-order-id",
  "issued_at": 1717000000,
  "expires_at": 0,
  "signature_b64": "..."
}
```

- `expires_at`: `0` = perpetual; otherwise Unix seconds.
- Signature is Ed25519 over the canonical payload (see `LicenseValidator::buildSigningPayload`).
- Same Ed25519 publisher key family as manifest signing (B.8).

Issue dev tokens: `python3 scripts/sign_license_token.py <product_id> -o ~/Library/Signal\ Studio/licenses/<product_id>.json`

## Author & marketplace (reserved v1)

Parsed and stored; not used by core in beta. Present in every manifest so marketplace UI can ship without schema changes.

```json
"author": {
  "name": "Acme Neuro",
  "contact": "support@acme.example",
  "url": "https://acme.example"
},
"marketplace": {
  "listing_id": "",
  "url": "",
  "tier": "free"
}
```

## Port types (frozen v1)

`signal_in`, `signal_out`, `view_in`, `view_out`, `data_in`, `data_out`, `test_data_in`, `target_in`, `target_out`, `model_in`, `model_out`, `hist_in`, `pred_in`, `truth_in`, `graph_in`, `graph_out`, `spikes_in`, `spikes_out`, `domain_target_data_in`, `synthetic_data_in`, `epochs_implicit`

## SDK

Python cards use `signalstudio_sdk`:

```python
from signalstudio_sdk import CardContext

def main():
    ctx = CardContext.from_argv()
    epochs = ctx.load_epochs()
    ctx.succeed("Done", n_samples=len(epochs))
```

## Run phase order (Option B invariant)

`manifest.run.phase` must match one of the phases in `RunPhaseOrder` (`Source/RunPhaseOrder.h`).
The scheduler executes phases in table order; within `ml_pipeline`, nodes run in topological
port order (`BuilderMlRunner::orderedMlNodeIdsForRunPhase`).

Debt: compact taxonomy refactor (Option A) is post-canary.

## Security (beta)

Third-party cards install under `{AppSupport}/SignalStudio/cards/user/` and run only when **Enable third-party cards** is ON in settings.
