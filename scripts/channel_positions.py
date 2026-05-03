"""
Electrode layout SSOT is `Resources/electrode_registry.json`, loaded by the C++
`ElectrodeRegistry` (10-10 / 10-20 canonical names and aliases).

Python loaders must not embed duplicate 10-20 tables or emit guessed coordinates.
When ingesting JSON, the host resolves each `Recording::Channel` name via the
registry first; optional legacy `channel_positions` in a file remains a fallback
for non-standard montages only (see MainComponent).

This module intentionally exports no position tables or resolver functions.
"""
