#pragma once

#include "Recording.h"
#include <memory>

/**
 * ICLabel : classification des composantes ICA via le pipeline officiel **mne-icalabel**
 * (topo / PSD / autocorr + ICLabelNet ONNX), exécuté dans un sous-processus Python
 * (`scripts/iclabel_run.py`).
 *
 * Dépendances : Python 3, paquets `mne`, `mne-icalabel`, `onnxruntime` (ou `torch`).
 * Variables d’environnement : `SIGNALSTUDIO_ICLABEL_PYTHON`, `SIGNALSTUDIO_ICLABEL_SCRIPT`,
 * `SIGNALSTUDIO_ICLABEL_PYDEPS` (dossier contenant le paquet `mne_icalabel` issu de `pip install --target`).
 *
 * `defaultModelFile()` / `loadModel()` conservent ONNX Runtime dans l’app pour usage optionnel ;
 * `classify()` utilise le modèle fourni par mne-icalabel dans l’environnement Python.
 */
class ICLabelClassifier
{
public:
    ICLabelClassifier();
    ICLabelClassifier (const ICLabelClassifier&) = delete;
    ICLabelClassifier& operator= (const ICLabelClassifier&) = delete;
    ICLabelClassifier (ICLabelClassifier&&) noexcept;
    ICLabelClassifier& operator= (ICLabelClassifier&&) noexcept;
    ~ICLabelClassifier();

    /** Ancien chemin ONNX embarqué — conservé pour référence / essais ; ICLabel via Python utilise le modèle du paquet mne-icalabel. */
    static juce::File defaultModelFile();

    /** Charge un graphe .onnx dans ONNX Runtime (optionnel ; non utilisé par classify). */
    bool loadModel (const juce::File& onnxFile, juce::String& errorMessage);

    bool isModelLoaded() const;

    /** Écrit les données nécessaires dans un dossier temporaire et lance `iclabel_run.py`.
        Met à jour `rec.icaClassifierLabels` (une étiquette par composante). */
    bool classify (Recording& rec, juce::String& errorMessage);

private:
    struct Pimpl;
    std::unique_ptr<Pimpl> pimpl;
};
