#!/bin/bash
# Script pour installer FOOOF dans le bon environnement Python
# Ce script essaie de trouver le Python utilisé par l'application

echo "========================================"
echo "Installation de FOOOF pour Signal Studio"
echo "========================================"
echo ""

# Essayer python3
if command -v python3 &> /dev/null; then
    echo "Python3 trouvé:"
    python3 --version
    echo ""
    echo "Installation de FOOOF avec python3..."
    if python3 -m pip install fooof; then
        echo ""
        echo "SUCCÈS! FOOOF installé avec python3."
        exit 0
    fi
    echo ""
    echo "Échec avec python3, essai avec --user..."
    if python3 -m pip install --user fooof; then
        echo ""
        echo "SUCCÈS! FOOOF installé avec python3 (--user)."
        exit 0
    fi
fi

# Essayer python
if command -v python &> /dev/null; then
    echo ""
    echo "Python trouvé:"
    python --version
    echo ""
    echo "Installation de FOOOF avec python..."
    if python -m pip install fooof; then
        echo ""
        echo "SUCCÈS! FOOOF installé avec python."
        exit 0
    fi
    echo ""
    echo "Échec avec python, essai avec --user..."
    if python -m pip install --user fooof; then
        echo ""
        echo "SUCCÈS! FOOOF installé avec python (--user)."
        exit 0
    fi
fi

echo ""
echo "========================================"
echo "ERREUR: Aucun Python fonctionnel trouvé!"
echo "========================================"
echo ""
echo "Veuillez installer Python ou configurer pyenv."
echo ""
exit 1

