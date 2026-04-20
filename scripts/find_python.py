#!/usr/bin/env python3
"""
Script de diagnostic pour trouver le Python utilisé par l'application C++
"""
import sys
import os
import subprocess
import json

def find_python():
    """Trouve le Python utilisé et teste l'installation de FOOOF"""
    result = {
        'python_executable': sys.executable,
        'python_version': sys.version,
        'python_path': sys.path,
        'fooof_installed': False,
        'fooof_import_error': None,
        'installation_command': None
    }
    
    # Tester si FOOOF est installé
    try:
        import fooof
        result['fooof_installed'] = True
        result['fooof_version'] = getattr(fooof, '__version__', 'unknown')
    except ImportError as e:
        result['fooof_installed'] = False
        result['fooof_import_error'] = str(e)
    
    # Générer la commande d'installation
    python_exe = sys.executable
    if ' ' in python_exe:
        python_exe = f'"{python_exe}"'
    
    result['installation_command'] = f'{python_exe} -m pip install fooof'
    result['installation_command_user'] = f'{python_exe} -m pip install --user fooof'
    
    return result

if __name__ == '__main__':
    result = find_python()
    print(json.dumps(result, indent=2))
    sys.stdout.flush()

