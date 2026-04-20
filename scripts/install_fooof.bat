@echo off
REM Script pour installer FOOOF dans le bon environnement Python
REM Ce script essaie de trouver le Python utilisé par l'application

echo ========================================
echo Installation de FOOOF pour Signal Studio
echo ========================================
echo.

REM Essayer python3
echo Tentative avec python3...
python3 --version >nul 2>&1
if %errorlevel% == 0 (
    echo Python3 trouve: 
    python3 --version
    echo.
    echo Installation de FOOOF avec python3...
    python3 -m pip install fooof
    if %errorlevel% == 0 (
        echo.
        echo SUCCES! FOOOF installe avec python3.
        goto :end
    )
    echo.
    echo Echec avec python3, essai avec --user...
    python3 -m pip install --user fooof
    if %errorlevel% == 0 (
        echo.
        echo SUCCES! FOOOF installe avec python3 (--user).
        goto :end
    )
)

REM Essayer python
echo.
echo Tentative avec python...
python --version >nul 2>&1
if %errorlevel% == 0 (
    echo Python trouve:
    python --version
    echo.
    echo Installation de FOOOF avec python...
    python -m pip install fooof
    if %errorlevel% == 0 (
        echo.
        echo SUCCES! FOOOF installe avec python.
        goto :end
    )
    echo.
    echo Echec avec python, essai avec --user...
    python -m pip install --user fooof
    if %errorlevel% == 0 (
        echo.
        echo SUCCES! FOOOF installe avec python (--user).
        goto :end
    )
)

REM Essayer py (launcher Windows)
echo.
echo Tentative avec py (launcher Windows)...
py --version >nul 2>&1
if %errorlevel% == 0 (
    echo Py trouve:
    py --version
    echo.
    echo Installation de FOOOF avec py...
    py -m pip install fooof
    if %errorlevel% == 0 (
        echo.
        echo SUCCES! FOOOF installe avec py.
        goto :end
    )
    echo.
    echo Echec avec py, essai avec --user...
    py -m pip install --user fooof
    if %errorlevel% == 0 (
        echo.
        echo SUCCES! FOOOF installe avec py (--user).
        goto :end
    )
)

echo.
echo ========================================
echo ERREUR: Aucun Python fonctionnel trouve!
echo ========================================
echo.
echo Veuillez installer Python ou configurer pyenv.
echo.

:end
echo.
echo ========================================
echo Appuyez sur une touche pour fermer...
pause >nul

