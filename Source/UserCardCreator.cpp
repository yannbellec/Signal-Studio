#include "UserCardCreator.h"
#include "CardRegistry.h"
#include "CardSettings.h"

namespace UserCardCreator
{
namespace
{
juce::String cardJsonTemplate (const juce::String& cardId,
                               const juce::String& displayName,
                               const juce::String& folderSlug)
{
    juce::DynamicObject::Ptr root (new juce::DynamicObject());
    root->setProperty ("schema_version", 1);
    root->setProperty ("id", cardId);
    root->setProperty ("display_name", displayName);
    root->setProperty ("version", "1.0.0");
    root->setProperty ("category", "user.features");

    juce::DynamicObject::Ptr exec (new juce::DynamicObject());
    exec->setProperty ("kind", "python");
    exec->setProperty ("entry", "run.py");
    exec->setProperty ("timeout_sec", 600);
    root->setProperty ("execution", juce::var (exec.get()));

    juce::DynamicObject::Ptr run (new juce::DynamicObject());
    run->setProperty ("phase", "ml_pipeline");
    run->setProperty ("topological", true);
    run->setProperty ("requires_epochs_bundle", true);
    root->setProperty ("run", juce::var (run.get()));

    juce::DynamicObject::Ptr ports (new juce::DynamicObject());
    ports->setProperty ("signal_out", true);
    ports->setProperty ("epochs_implicit", true);
    juce::DynamicObject::Ptr dataOut (new juce::DynamicObject());
    dataOut->setProperty ("enabled", true);
    dataOut->setProperty ("labels", juce::var (juce::Array<juce::var> { "DATA" }));
    ports->setProperty ("data_out", juce::var (dataOut.get()));
    root->setProperty ("ports", juce::var (ports.get()));

    juce::DynamicObject::Ptr param (new juce::DynamicObject());
    param->setProperty ("key", "use_abs");
    param->setProperty ("label", "Absolute mean");
    param->setProperty ("widget", "bool");
    param->setProperty ("default", true);
    root->setProperty ("params", juce::var (juce::Array<juce::var> { juce::var (param.get()) }));

    juce::DynamicObject::Ptr ui (new juce::DynamicObject());
    ui->setProperty ("kind", "juce_generic");
    ui->setProperty ("bridge_version", 1);
    ui->setProperty ("params_binding", "by_key");
    root->setProperty ("ui", juce::var (ui.get()));

    juce::DynamicObject::Ptr license (new juce::DynamicObject());
    license->setProperty ("required", false);
    license->setProperty ("product_id", cardId);
    root->setProperty ("license", juce::var (license.get()));

    juce::DynamicObject::Ptr author (new juce::DynamicObject());
    author->setProperty ("name", juce::String());
    author->setProperty ("contact", juce::String());
    author->setProperty ("url", juce::String());
    root->setProperty ("author", juce::var (author.get()));

    juce::DynamicObject::Ptr marketplace (new juce::DynamicObject());
    marketplace->setProperty ("listing_id", juce::String());
    marketplace->setProperty ("url", juce::String());
    marketplace->setProperty ("tier", "free");
    root->setProperty ("marketplace", juce::var (marketplace.get()));

    juce::DynamicObject::Ptr emit (new juce::DynamicObject());
    emit->setProperty ("kind", "data_matrix");
    emit->setProperty ("port", "data_out");
    juce::DynamicObject::Ptr artifacts (new juce::DynamicObject());
    artifacts->setProperty ("emits", juce::var (juce::Array<juce::var> { juce::var (emit.get()) }));
    root->setProperty ("artifacts", juce::var (artifacts.get()));

    juce::ignoreUnused (folderSlug);
    return juce::JSON::toString (juce::var (root.get()), true);
}

juce::String runPyTemplate()
{
    return R"(#!/usr/bin/env python3
"""User card template: per-channel mean amplitude (runs without edits).

Edit this file and card.json in your external editor after creation.
"""
from __future__ import annotations

import numpy as np

from signalstudio_sdk import CardContext
from signalstudio_sdk.context import ARTIFACT_MANIFEST


def main(ctx: CardContext) -> None:
    epochs = ctx.load_epochs()
    data = np.asarray(epochs.get_data(), dtype=np.float64)
    use_abs = bool(ctx.params.get("use_abs", True))
    # (n_epochs, n_channels, n_times) -> one feature per channel
    if use_abs:
        x = np.mean(np.abs(data), axis=2)
    else:
        x = np.mean(data, axis=2)

    x_path = ctx.work_dir / "X.npy"
    np.save(x_path, x)

    manifest = {
        "kind": "data_matrix",
        "X": str(x_path),
        "n_samples": int(x.shape[0]),
        "n_features": int(x.shape[1]),
        "feature_type": "channel_mean",
    }
    ctx.write_artifact_manifest(manifest)
    ctx.write_result(
        True,
        summary=f"Channel mean {x.shape[0]} x {x.shape[1]}",
        manifest=ARTIFACT_MANIFEST,
        extra={"n_samples": int(x.shape[0]), "n_features": int(x.shape[1])},
    )


if __name__ == "__main__":
    CardContext.run_main(main)
)";
}
} // namespace

juce::File userCardsRootDirectory()
{
    return CardRegistry::instance().userCardsRoot();
}

juce::String toSnakeCaseSlug (const juce::String& displayName)
{
    juce::String slug;
    slug.preallocateBytes ((size_t) displayName.length() + 8);

    bool prevUnderscore = false;
    for (auto c : displayName.trim().toLowerCase())
    {
        if (juce::CharacterFunctions::isLetterOrDigit (c))
        {
            slug += c;
            prevUnderscore = false;
        }
        else if (! prevUnderscore)
        {
            slug += '_';
            prevUnderscore = true;
        }
    }

    while (slug.startsWithChar ('_'))
        slug = slug.substring (1);
    while (slug.endsWithChar ('_'))
        slug = slug.dropLastCharacters (1);

    return slug;
}

bool isValidSlug (const juce::String& slug)
{
    if (slug.length() < 2 || slug.length() > 64)
        return false;
    if (! juce::CharacterFunctions::isLetter (slug[0]))
        return false;
    for (auto c : slug)
    {
        if (c == '_')
            continue;
        if (! juce::CharacterFunctions::isLetterOrDigit (c))
            return false;
    }
    return true;
}

bool createUserCard (const juce::String& displayName, CreatedCard& out, juce::String& errorOut)
{
    errorOut.clear();
    out = {};

    const juce::String trimmed = displayName.trim();
    if (trimmed.isEmpty())
    {
        errorOut = "Card name is required.";
        return false;
    }

    const juce::String slug = toSnakeCaseSlug (trimmed);
    if (! isValidSlug (slug))
    {
        errorOut = "Name must yield a valid folder name (letters, digits, underscores; start with a letter).";
        return false;
    }

    const auto root = userCardsRootDirectory();
    if (! root.createDirectory())
    {
        errorOut = "Could not create user cards folder.";
        return false;
    }

    const juce::File folder = root.getChildFile (slug);
    if (folder.exists())
    {
        errorOut = "A card folder already exists: " + folder.getFileName();
        return false;
    }

    if (! folder.createDirectory())
    {
        errorOut = "Could not create card folder.";
        return false;
    }

    const juce::String cardId = "user." + slug;
    const juce::File cardJson = folder.getChildFile ("card.json");
    const juce::File runPy = folder.getChildFile ("run.py");

    if (! cardJson.replaceWithText (cardJsonTemplate (cardId, trimmed, slug)))
    {
        folder.deleteRecursively();
        errorOut = "Could not write card.json.";
        return false;
    }

    if (! runPy.replaceWithText (runPyTemplate()))
    {
        folder.deleteRecursively();
        errorOut = "Could not write run.py.";
        return false;
    }

    out.folder = folder;
    out.cardId = cardId;
    out.displayName = trimmed;
    out.folderSlug = slug;
    return true;
}

void registerCreatedCard()
{
    if (! CardSettings::thirdPartyCardsEnabled())
        CardSettings::setThirdPartyCardsEnabled (true);
    else
        CardRegistry::instance().reload();
}

void revealCardFolder (const juce::File& folder)
{
    if (folder.isDirectory())
        folder.revealToUser();
}
} // namespace UserCardCreator
