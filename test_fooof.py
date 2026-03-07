#!/usr/bin/env python3
"""
Script de test pour vérifier que FOOOF peut être importé
"""
import sys

print(f"Python executable: {sys.executable}", file=sys.stderr)
print(f"Python version: {sys.version}", file=sys.stderr)
sys.stderr.flush()

try:
    import fooof
    print(f"SUCCESS: FOOOF imported successfully!", file=sys.stderr)
    print(f"FOOOF version: {getattr(fooof, '__version__', 'unknown')}", file=sys.stderr)
    sys.stderr.flush()
    print("FOOOF_OK")
    sys.exit(0)
except ImportError as e:
    print(f"ERROR: Failed to import FOOOF: {e}", file=sys.stderr)
    print(f"Python path: {sys.path}", file=sys.stderr)
    sys.stderr.flush()
    print("FOOOF_NOT_FOUND")
    sys.exit(1)
except Exception as e:
    print(f"ERROR: Unexpected error: {e}", file=sys.stderr)
    sys.stderr.flush()
    print("FOOOF_ERROR")
    sys.exit(1)

