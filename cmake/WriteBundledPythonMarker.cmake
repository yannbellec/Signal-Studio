# POST_BUILD: write absolute path to bundled venv python (used as resolveInterpreter fallback).
if (NOT MARKER_FILE OR NOT PYTHON_EXE)
    message (FATAL_ERROR "WriteBundledPythonMarker.cmake requires MARKER_FILE and PYTHON_EXE")
endif()
file (WRITE "${MARKER_FILE}" "${PYTHON_EXE}\n")
