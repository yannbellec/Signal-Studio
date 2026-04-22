#pragma once

#include "Recording.h"
#include <memory>

/**
 * ICLabel-style DNN (ONNX). Charge un .onnx, exécute l’inférence sur les signaux
 * independants (composantes ICA en colonnes de \a Recording::channels).
 *
 * Le chemin par défaut pointe vers un emplacement factice (dossier app data) : placez
 * votre vrai .onnx à cet emplacement, ou appellez loadModel() explicitement.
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

    /** Dossier factice : ~/Library/Application Support/Signal Studio/models/iclabel_dnn.onnx (macOS). */
    static juce::File defaultModelFile();

    /** Recharge le graphe (.onnx). */
    bool loadModel (const juce::File& onnxFile, juce::String& errorMessage);

    bool isModelLoaded() const;

    /**
     * Utilise `Recording::icaTimeCourses` (décompositions ICA) et, pour un modèle complet,
     * `icaTopography` peut être joint au tenseur d’entrée (à brancher selon le .onnx).
     * Met à jour `rec.icaClassifierLabels` (aligné sur `icaTimeCourses.size()`).
     */
    bool classify (Recording& rec, juce::String& errorMessage);

private:
    struct Pimpl;
    std::unique_ptr<Pimpl> pimpl;
};
