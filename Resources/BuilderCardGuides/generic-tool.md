# Generic BUILDER Tool

> Fallback guide when no card-specific markdown exists in Resources/BuilderCardGuides.

> [!NOTE]
> Add a specific guide file to replace this fallback for your tool.


## Overview

Signal Studio loads per-card guides from `Resources/BuilderCardGuides/<key>.md` where `<key>` is derived from the sbuilder filename, `builtinId`, or `filterType`. When no specific file exists, the inspector falls back to this **generic-tool** guide. Custom `.sbuilder` tools from the library follow the same port conventions: **IN** / **OUT** for processing, **VIEW IN** / **VIEW OUT** for monitors.

---

## When to use

- Custom or newly added library tools
- Missing guide key after rename
- Third-party sbuilder cards

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | varies | Upstream pipeline data |
| OUT | varies | Processed output |
| VIEW OUT / VIEW IN | preview | Optional visualization ports |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Tool parameters | varies | from sbuilder defaults | See card inspector and JSON defaults |

---

## Pipeline placement

Follow category folder hints in the Cards panel (01_Data through 07_Viewers).

---

## Run workflow

- Read description in sbuilder JSON ui.description
- Wire IN from compatible upstream card
- Run if execution uses MNE Python (reject runner scripts)
- Link matching monitor VIEW IN after Run when available

---

## Monitors / VIEW IN

Check 07_Viewers category for monitors matching your tool name. Connect VIEW IN ← VIEW OUT.

---

## Tips & pitfalls

- Rename sbuilder file to kebab-case to match guide key slug
- See BuilderCardGuide.cpp for key resolution order
- Add a dedicated <key>.md to override this fallback

---

## Technical reference

Key resolution: eeg-source; ML/SVM cards use dedicated keys (svm, bandpower-extractor, etc.); else sbuilder filename; else slugify(builtinId); else filterType map. See BuilderCardGuide.cpp.