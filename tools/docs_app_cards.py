"""Every card of the public edition, described in plain words.

The list of cards comes from the app (editions/public.json). The setting names are the
labels the app shows on the card (read from the card manifests, the card contracts and
the C++ parameter rows). The words that explain them are written by hand, short and plain.

Each card:  id, name, family, what, when, settings, tip
  settings: list of (label in the app, what it does, default or "")
"""

FAMILIES = [
    # id, title, one line, the step of the run it belongs to
    ("events", "Events", "Read the markers in your recording, rename them, move them in time.", "events"),
    ("prepare", "Cut and channels", "Keep the part you want, change the sample rate, remove or repair channels.", "python"),
    ("filters", "Filters", "Remove slow drifts, fast noise and the power line hum.", "native"),
    ("reference", "Reference", "Choose what every electrode is measured against.", "native"),
    ("artifacts", "Artifacts and bad data", "Find blinks, muscle noise, bad channels and bad trials, then fix or drop them.", "mixed"),
    ("epochs", "Epochs and averages", "Cut the recording into short pieces around events, then average them.", "python"),
    ("spectra", "Frequencies", "See how much power there is at each frequency, and how it changes in time.", "python"),
    ("connectivity", "Connectivity", "Measure how much two electrodes move together.", "python"),
    ("stats", "Measures and statistics", "Put numbers on an ERP and compare two conditions or a whole group.", "python"),
    ("sources", "Sources", "Guess where in the brain a signal comes from.", "python"),
    ("plots", "Plots and monitors", "Cards that only show things. They never change the data.", "monitor"),
    ("export", "Export", "Save the data at any point of the pipeline.", "python"),
    ("ml", "Machine learning", "Teach a model to tell two or more conditions apart.", "ml"),
    ("dl", "Deep learning", "Build a neural network from layer cards and train it.", "ml"),
    ("other", "Composite", "A group of cards packed into one card.", "native"),
    ("ai", "AI assistants", "Cards that open a chat with an AI that can use the app for you.", "assistant"),
]

C = []


def card(cid, name, family, what, when="", settings=(), tip=""):
    C.append({"id": "signalstudio." + cid, "name": name, "family": family, "what": what,
              "when": when, "settings": list(settings), "tip": tip})


# ------------------------------------------------------------------ events
card("event_read", "Read Events", "events",
     "Reads the event markers (triggers) that are saved inside your recording. A marker is a "
     "small note in time, like \"a picture was shown here\". Most other cards need them.",
     "Almost always, when your study has events. Put it right after the recording.",
     [("Source", "Take the markers from the recording itself, or from a separate marker file.", "embedded"),
      ("Import path", "The marker file, if you chose a separate file.", "")],
     "If the card finds no events, open the recording in the Visualizer and look for markers there first.")
card("event_mapper", "Event Mapper", "events",
     "Gives names to the event codes, merges codes together, or keeps only some of them. "
     "For example code 11 and code 12 can both become \"target\".",
     "When your codes are numbers and you want readable condition names, or when you need to group codes.",
     [("Rules", "A small table: which code becomes which name. A rule can also say \"only if it is followed by this other event within this many ms\" (useful to keep only correct answers).", ""),
      ("Drop unmapped", "Remove the events that no rule matches.", "Off")],
     "Open the rules window from the card. The rules are saved with the pipeline.")
card("latency_shifter", "Latency Shifter", "events",
     "Moves events a little in time. Screens and sound cards often show the stimulus a few "
     "milliseconds after the marker was written. This card puts the marker back where it should be.",
     "When you know the delay of your setup (often written in the paper or measured with a photodiode).",
     [("Target events", "Which events to move.", "all"),
      ("Shift (ms)", "How many milliseconds. A positive number moves events later.", "0")])

# ------------------------------------------------------------------ prepare
card("crop", "Crop", "prepare",
     "Keeps only a part of the recording, between a start time and an end time.",
     "When the start or the end of the file is junk, or when you only want one block.",
     [("Start", "Where to start, in seconds.", "0"),
      ("End", "Where to stop, in seconds. A negative value means \"until the end of the file\".", "-1"),
      ("Include tmax", "Keep the very last sample at the end time.", "On")])
card("resample", "Resample", "prepare",
     "Changes the number of samples per second. Fewer samples make every next step faster.",
     "When your file has a high rate (1000 Hz or more) and you do not need fast frequencies.",
     [("Target rate", "The new sample rate in Hz.", "250"),
      ("Input", "Work on the continuous signal, on epochs, or let the card choose.", "auto"),
      ("Resample epochs", "Also change the epochs if there are some.", "On"),
      ("npad", "Padding used by the resampling. Leave it on auto.", "auto"),
      ("Skip if near", "Do nothing if the rate is already close to the target.", ""),
      ("Summary plot", "Draw a small before and after figure.", "")],
     "Keep the new rate at least 3 times higher than the highest frequency you care about.")
card("drop_channels", "Drop Channels", "prepare",
     "Removes channels you do not want, like ECG, EMG, or a status channel. It can also do the "
     "opposite: keep only the channels you list.",
     "Early, before ICA and epoching, so that non EEG channels do not get mixed in.",
     [("Mode", "drop = remove the listed channels. pick = keep only the listed channels.", "drop"),
      ("Channel list", "The names of the channels, separated by commas.", ""),
      ("Input", "Continuous signal or epochs.", "raw")])
card("manual_interpolation", "Manual Interpolation", "prepare",
     "Repairs channels you marked as bad. The card rebuilds them from their neighbours "
     "(spherical spline, the same method as MNE).",
     "After you found a dead or very noisy electrode, before epoching.",
     [("Bad channels", "The channels to repair.", ""),
      ("Interpolation mode", "accurate or fast.", "accurate"),
      ("Reset bads", "Forget the bad list that was there before.", "On"),
      ("Input", "Continuous signal or epochs.", "raw")],
     "It needs electrode positions. Most recordings have them; if not, a standard 10-20 montage is used when the names match.")
card("channel_operations", "Channel Operations", "prepare",
     "Makes new channels with small equations, the way ERPLAB does. For example "
     "\"nch1 = ch1 - (ch9+ch27)/2 Label FP1\". You can paste an ERPLAB equation file.",
     "To re-reference to some electrodes, to build bipolar eye channels, or to rename and reorder channels.",
     [("Equations", "One equation per line, or the path of an ERPLAB equation file.", "")])

# ------------------------------------------------------------------ filters
FILTER_COMMON = [("Order (slope)", "How steep the filter is. Higher is steeper but can ring more.", "2"),
                 ("Architecture", "IIR (fast, like most EEG software) or FIR (linear phase).", "IIR"),
                 ("Phase", "Zero-phase runs the filter forward and backward so peaks do not move in time.", "Zero-phase")]
card("high_pass", "High Pass", "filters",
     "Removes the very slow waves (drifts) and keeps the faster ones. Sweat and moving cables make slow drifts.",
     "Almost always, as the first filter.",
     [("Active", "Turn the filter on or off without removing the card.", "On"),
      ("Cutoff", "Below this frequency the signal is removed. 0.1 Hz for ERPs, 1 Hz before ICA.", "0.5 Hz")]
     + FILTER_COMMON + [("Transition band", "How wide the zone between kept and removed is (FIR).", "")],
     "A high cutoff (like 1 Hz) can change the shape of slow ERPs such as the P3. Use 0.1 Hz for ERPs.")
card("low_pass", "Low Pass", "filters",
     "Removes the fast waves and keeps the slower ones. Muscle noise is mostly fast.",
     "For ERPs (often 30 or 40 Hz), or before lowering the sample rate.",
     [("Active", "Turn the filter on or off.", "On"),
      ("Cutoff", "Above this frequency the signal is removed.", "40 Hz")] + FILTER_COMMON
     + [("Transition band", "How wide the zone between kept and removed is (FIR).", "")])
card("band_pass", "Band Pass", "filters",
     "Keeps one band of frequencies and removes what is below and above. "
     "It has presets for the classic EEG bands (delta, theta, alpha, beta, gamma).",
     "When you only want one rhythm, for example alpha (8 to 13 Hz) for motor imagery.",
     [("EEG band", "A preset: Delta, Theta, Alpha, Beta or Gamma.", "Alpha"),
      ("Low", "Lower edge in Hz.", "8"), ("High", "Upper edge in Hz.", "13")] + FILTER_COMMON)
card("notch", "Notch", "filters",
     "Removes one narrow frequency: the hum of the power line (50 Hz in Europe, 60 Hz in America). "
     "It can also remove the harmonics (100, 150 Hz...).",
     "When you see a sharp peak at 50 or 60 Hz in the spectrum.",
     [("Type", "The filter family: Butterworth (BUT), Bessel, Chebyshev or Elliptic.", "BUT"),
      ("Cutoff", "The frequency to remove.", "50 Hz"),
      ("Harmonics", "How many multiples of it to remove too.", "1"),
      ("Bandwidth", "How wide the cut is, in Hz.", "1.67 Hz"),
      ("Q", "Another way to say the width. Higher Q means narrower.", "30"),
      ("Order", "How steep the cut is.", "2")],
     "If you already low-pass at 40 Hz, you may not need a notch at all.")
card("detrend", "Detrend", "filters",
     "Removes a straight line (or a slow curve) from the signal, so it stays around zero.",
     "On short epochs or recordings with a slow slope, when a high-pass is not wanted.",
     [("Type", "constant = remove the mean, linear = remove a straight line, poly = remove a curve.", "linear"),
      ("Polynomial order", "How bendy the curve is, for poly.", "2")])
card("erplab_filter", "ERPLAB Filter", "filters",
     "A Butterworth filter that follows ERPLAB's own rules exactly, so you get the same samples as ERPLAB in MATLAB.",
     "When you reproduce a study made with ERPLAB, for example ERP CORE.",
     [("Type", "highpass, lowpass or bandpass.", "highpass"),
      ("Low cutoff", "In Hz.", "0.1"), ("High cutoff", "In Hz.", "30"),
      ("Order", "ERPLAB order. 2 means 12 dB per octave.", "2"),
      ("Remove DC first", "Remove the mean before filtering, like ERPLAB.", "On"),
      ("Channels", "Empty means all channels.", ""),
      ("Apply to", "Continuous signal, epochs, or automatic.", "auto")])

# ------------------------------------------------------------------ reference
card("car", "CAR", "reference",
     "Common average reference. At each moment it takes the mean of all electrodes and subtracts it "
     "from each one. It is a simple and common choice.",
     "With many electrodes (32 or more) that cover the head well.",
     [("Active", "On or off.", "On"),
      ("Min channels", "Do nothing if there are fewer channels than this.", "1"),
      ("Include excluded", "Also use channels marked as bad in the mean.", "Off")])
card("reref", "Re-reference", "reference",
     "Changes the reference to the electrodes you choose: one electrode (like Cz), the mean of a few "
     "(like both mastoids), the average, or REST.",
     "When your paper says \"referenced to the mastoids\" or similar.",
     [("Reference mode", "average, single, list (the mean of several) or REST.", "single"),
      ("Reference channels", "The names, like Cz or TP9,TP10.", "Cz")],
     "This card runs in Python. Put the native filters before it, or they may be skipped.")
card("bipolar", "Bipolar", "reference",
     "Makes bipolar channels: each new channel is one electrode minus its neighbour. "
     "It is common for intracranial and clinical recordings.",
     "For sEEG or ECoG contacts on the same electrode, or for clinical EEG montages.",
     [("Matching scheme", "How neighbours are paired.", ""),
      ("Drop bad contacts", "Skip pairs that use a bad contact.", "")])
card("csd", "CSD", "reference",
     "Current source density (also called surface Laplacian). It makes the scalp map sharper and "
     "removes the effect of the reference.",
     "When you want very local maps or local connectivity. It needs electrode positions.",
     [("Active", "On or off.", "On"),
      ("Lambda", "Smoothing. Bigger means smoother.", "1e-5"),
      ("Spline m", "Spline order.", "4"),
      ("Head radius", "In metres.", "0.09")])

# ------------------------------------------------------------------ artifacts
card("ica", "ICA", "artifacts",
     "Independent component analysis. It splits the signal into components. Some components are "
     "eye blinks, heart beats or muscle. You remove those, and the rest of the signal stays.",
     "To remove blinks and eye movements without throwing away trials.",
     [("Method", "The ICA algorithm (for example FastICA, Infomax, Picard).", ""),
      ("Max iter / Tolerance", "When the algorithm stops trying to improve.", ""),
      ("Seed", "A number that makes the result the same each time you run.", ""),
      ("Reject", "Which components to remove: chosen automatically (by correlation with the eye channels) or by their numbers.", ""),
      ("Output", "Clean signal, or the components themselves.", "")],
     "ICA works best on data high-passed at 1 Hz. The card does this for the fit only, then applies the result to your real data. "
     "The card shows ICLabel guesses for each component to help you choose.")
card("ica_from_file", "ICA from File", "artifacts",
     "Removes ICA components using weights that were saved before, in an EEGLAB .set file. "
     "A new ICA run never gives exactly the same components, so this is how you reproduce a paper exactly.",
     "When a study shares its ICA weights (ERP CORE does).",
     [("ICA weights file", "Where the .set file is. {dir}, {subject} and {name} are filled in for each recording.", "{dir}/{name}_ica.set"),
      ("Components to remove", "Numbers starting at 1, or a table with one line per participant.", ""),
      ("Subject id from file name", "Optional rule to find the participant id in the file name.", "")])
card("asr", "ASR", "artifacts",
     "Artifact Subspace Reconstruction. It finds short bursts of big noise in the continuous signal "
     "and rebuilds those moments from the clean parts (Mullen et al. 2015).",
     "For recordings with movement or many short bursts, before epoching.",
     [("Input", "Continuous signal only.", "raw"),
      ("Cutoff", "How unusual a burst must be to be cleaned, in standard deviations. Lower cleans more.", "20")])
card("prep", "PREP Pipeline", "artifacts",
     "The PREP pipeline (Bigdely-Shamlo et al. 2015): removes line noise, finds noisy channels, "
     "repairs them, and sets a robust average reference.",
     "As a first clean-up for large datasets where you cannot check every file by hand.",
     [("Input", "Continuous signal only.", "raw"),
      ("Line frequency", "50 or 60 Hz.", "50"),
      ("RANSAC", "Use RANSAC to find bad channels. Slower but finds more.", "On")])
card("wavelet_threshold", "Wavelet Thresholding", "artifacts",
     "Removes artifacts with wavelets, like the HAPPE pipeline (Gabard-Durnam et al. 2018). "
     "It is made for short or noisy recordings, such as infants.",
     "When you have few data and cannot drop trials.",
     [("Input", "Continuous signal only.", "raw"),
      ("Wavelet", "coif4, db4, sym4 or haar.", "coif4"),
      ("Threshold", "universal or 3sd.", "universal"),
      ("Levels", "How many levels. 0 = automatic.", "0")])
card("faster", "FASTER", "artifacts",
     "Finds bad channels, bad epochs, and bad channels inside single epochs with simple z-scores "
     "(Nolan et al. 2010).",
     "After epoching, when you want an automatic and quick clean-up.",
     [("|z| threshold", "How far from normal a value must be to be called bad.", "3"),
      ("Step 1: bad channels", "On or off.", "On"),
      ("Step 2: bad epochs", "On or off.", "On"),
      ("Step 4: channels inside epochs", "On or off.", "On")])
card("mne_threshold", "MNE Threshold", "artifacts",
     "Drops epochs where the signal goes too high (peak to peak) or stays too flat. Simple and clear.",
     "After epoching, nearly always.",
     [("peak eeg", "Maximum peak to peak for EEG channels, in microvolts.", "150"),
      ("peak eog", "Maximum for eye channels.", "250"),
      ("flat eeg / flat eog", "Minimum peak to peak. Below this the channel is called flat.", "1"),
      ("target", "Work on epochs or on the continuous signal.", "Epochs"),
      ("moving window / window step", "Look inside a moving window instead of the whole epoch (like ERPLAB).", "Whole epoch"),
      ("joint probability / kurtosis", "Extra tests, like EEGLAB. Off by default.", "Off")])
card("autoreject", "AutoReject", "artifacts",
     "Learns a good threshold for each channel from your data (Jas et al. 2017). Then it repairs "
     "small problems and drops epochs that are too bad.",
     "After epoching, when you do not want to choose thresholds yourself.",
     [("consensus", "Share of channels that must be bad before the whole epoch is dropped.", "0.5"),
      ("search consensus", "Try several values and keep the best.", "Off"),
      ("interpolate", "Repair bad channels inside an epoch instead of dropping it.", "On"),
      ("cv folds", "How many parts the data is split into to learn the threshold.", "10"),
      ("n_interp", "How many channels it may repair. A few lists to choose from.", "[1, 4, 8]"),
      ("mode", "Fast (random search) or Exhaustive (Bayesian).", "Fast"),
      ("random_state", "Fixed number so you get the same result each run.", "42"),
      ("Channels", "Which channels to check.", "")],
     "It is slow on big datasets. Try it on one file first.")
card("erplab_artifact_detection", "ERPLAB Artifact Detection", "artifacts",
     "Runs ERPLAB's artifact tests on epochs: extreme values, moving window peak to peak, and step. "
     "It can also interpolate channels first, with values per participant taken from a paper's tables.",
     "When you reproduce an ERPLAB study exactly.",
     [("Steps", "One test per line, written like ERPLAB (for example moving_window threshold=100 size=200 step=100).", ""),
      ("Tables", "Per participant values, as CSV, or a file path.", ""),
      ("Positions", "Electrode positions for interpolation (BESA .elp).", ""),
      ("Subject id from file name", "Optional.", "")])

# ------------------------------------------------------------------ epochs
card("epoching", "Epoching", "epochs",
     "Cuts the continuous recording into short pieces (epochs) around each event. For example "
     "from 200 ms before a picture to 800 ms after it.",
     "For every ERP or event study. It needs Read Events before it.",
     [("tmin", "Start of each epoch, in seconds, relative to the event. Negative means before.", "-0.2"),
      ("tmax", "End of each epoch, in seconds.", "0.8"),
      ("at create", "Do the baseline correction right away, when the epochs are made.", ""),
      ("bmin / bmax", "The baseline window, in seconds. Only used when at create is on.", ""),
      ("drop bad", "Drop epochs that touch a part marked BAD.", "On"),
      ("dup events", "What to do when two events fall on the same sample: Drop, Merge or Error.", "Drop"),
      ("FFT fit", "Pad or crop epochs so their length suits later spectral cards.", "")],
     "Keep the epochs a bit longer than the window you will measure. Filters and wavelets need some room at the edges.")
card("fixed_length_epochs", "Fixed-Length Epochs", "epochs",
     "Cuts the recording into pieces of the same length, one after the other, without events.",
     "For resting state and sleep, or any recording without markers.",
     [("Epoch length", "In seconds.", "3"), ("Overlap", "In seconds.", "0"),
      ("Start", "Where to begin, in seconds.", "0"), ("Stop", "Where to end. 0 means the end.", "0")])
card("baseline_correction", "Baseline Correction", "epochs",
     "Subtracts the mean of a short window before the event from each epoch, so every epoch starts around zero.",
     "After epoching, if you did not do it in the Epoching card.",
     [("Baseline start", "In seconds.", "-0.2"), ("Baseline end", "In seconds.", "0"),
      ("Mode", "mean (subtract), or ratio, logratio, percent, zscore, zlogratio (for power).", "mean")])
card("averaging", "Averaging", "epochs",
     "Averages all the epochs of one condition. Noise goes down, and the ERP appears.",
     "For ERP studies, after cleaning the epochs.",
     [("Event", "Which condition to average.", "target"),
      ("min epochs", "Do not average if there are fewer epochs than this.", "1"),
      ("clean epochs", "Use only the epochs that passed the rejection cards.", "On"),
      ("plot joint", "Draw the curve with small maps on top.", "On")])
card("concatenate_epochs", "Concatenate Epochs", "epochs",
     "Joins two sets of epochs into one, for example two runs of the same session.",
     "When a study is split in several files or branches.",
     [("Match channels", "Both sets must have the same channels.", "On"),
      ("Sort events", "Sort the result by event code.", "On")],
     "It has two inputs, IN A and IN B.")

# ------------------------------------------------------------------ spectra
card("psd_welch", "PSD Welch", "spectra",
     "Power spectrum with Welch's method: how strong each frequency is, averaged over time.",
     "To see alpha, the line noise, or to check a filter.",
     [("event", "Only use epochs of this condition. Empty means all.", ""),
      ("fmin / fmax", "The frequency range, in Hz.", "0 / 50"),
      ("n_fft", "Length of each piece. Longer gives finer frequency steps.", "1024"),
      ("overlap", "Overlap between pieces, in %.", "50"),
      ("window", "The window shape.", ""),
      ("Channels", "Which channels.", ""),
      ("plot 2d", "Draw the spectrum.", "On")])
card("psd_multitaper", "PSD Multitaper", "spectra",
     "Power spectrum with several tapers. It is smoother and steadier than Welch on short data.",
     "On short epochs.",
     [("bandwidth", "How much the frequencies are smoothed, in Hz.", "4"),
      ("fmin / fmax", "The frequency range, in Hz.", "0 / 50"),
      ("adaptive", "Adaptive weights.", "Off"), ("low_bias", "Only use tapers with low bias.", "On"),
      ("normalization", "length or full.", "length")])
card("band_power", "Band Power", "spectra",
     "Gives one number per band and per channel: the power in delta, theta, alpha, beta and gamma. "
     "It can also compute an asymmetry index between left and right channels.",
     "For resting state, or to make simple features for machine learning.",
     [("PSD", "Welch or multitaper.", "welch"),
      ("delta, theta, alpha, beta, gamma low / high", "The edges of each band, in Hz.", "1-4, 4-8, 8-13, 13-30, 30-45"),
      ("mode", "relative (share of the total) or absolute.", "relative"),
      ("index", "Off, asymmetry ln(R) - ln(L), or lateralization (R-L)/(R+L).", "Off"),
      ("left channels / right channels", "For the index.", "")])
card("specparam", "Spectral Parameterization", "spectra",
     "Also known as FOOOF (Donoghue et al. 2020). It splits the spectrum in two: the smooth 1/f "
     "background, and the real peaks (like alpha) on top of it.",
     "When you want to know if alpha really changed, or only the background.",
     [("Input", "Epochs or the continuous signal.", "epochs"),
      ("Min / Max frequency", "In Hz.", "1 / 40"),
      ("Aperiodic mode", "fixed or knee.", "fixed"),
      ("Peak width min / max", "In Hz.", "0.5 / 12"),
      ("Max peaks", "How many peaks at most.", "6"),
      ("Peak threshold", "How tall a peak must be, in standard deviations.", "2"),
      ("Welch window / overlap", "For the spectrum it computes first.", "2 s / 0.5"),
      ("Channels", "Empty means all.", "")])
card("morlet_tfr", "Morlet TFR", "spectra",
     "Time-frequency map with Morlet wavelets: power at each frequency and each moment. You see "
     "bursts and drops of rhythms after an event.",
     "To see alpha going down or beta coming back after a movement.",
     [("fmin / fmax / n_freqs", "Frequency range and how many frequencies.", "4 / 40"),
      ("n_cycles / cycles", "Wavelet length: fixed cycles, or frequency / 2.", "7"),
      ("Measure", "Power or ITC (inter-trial coherence).", "Power"),
      ("Baseline", "None, dB, Percent, z-score or Ratio.", ""),
      ("Baseline start / end", "In seconds.", ""),
      ("decim", "Keep one sample out of N, to go faster.", "1"),
      ("avg epochs", "Average the epochs.", ""),
      ("heatmap", "Draw the map.", ""),
      ("channel output", "Aggregate or Per channel.", "")])

# ------------------------------------------------------------------ connectivity
card("functional_connectivity", "Functional Connectivity", "connectivity",
     "Measures for each pair of channels how much they move together in one frequency band. "
     "It gives a matrix and a chord plot.",
     "For network questions, often in resting state.",
     [("metric", "wPLI, PLV, PLI, ciPLV, Coherence, Imaginary Coherence, Correlation, Debiased wPLI².", "wPLI"),
      ("frequency", "Delta, Theta, Alpha, Beta, Gamma or Custom.", "Alpha"),
      ("Band from / Band to", "For Custom, in Hz.", ""),
      ("Surrogates", "How many shuffled copies to make p-values. 0 = none.", ""),
      ("heatmap / chord", "Which figures to draw.", ""),
      ("channels", "Which channels.", "")],
     "Volume conduction makes nearby electrodes look connected. wPLI and imaginary coherence are less fooled by it.")

# ------------------------------------------------------------------ stats
card("erp_measure", "ERP Measure", "stats",
     "Averages one condition (or the difference A minus B) and measures it in a time window: "
     "mean amplitude, peak, 50% area latency, or onset.",
     "To get the numbers you put in a table, like \"P3 mean amplitude 300-600 ms at Pz\".",
     [("Condition A", "The condition to measure.", ""),
      ("Minus condition B", "Empty means none. If set, the card measures A minus B.", ""),
      ("Channels", "Empty means all.", "Pz"),
      ("Window start / end", "In ms.", "300 / 600"),
      ("Measure", "mean, peak, area50 or onset.", "mean"),
      ("Polarity", "positive or negative peak.", "positive"),
      ("Rules", "default, or erplab to get the same numbers as ERPLAB.", "default"),
      ("Wave", "a_minus_b, contra_minus_ipsi, contra, ipsi (for N2pc, LRP).", "a_minus_b"),
      ("Channel pair", "left,right pair for contra / ipsi.", ""),
      ("Low-pass before measuring", "0 = off.", "0"),
      ("Baseline before measuring", "For example -200,0.", ""),
      ("Local peak", "Samples on each side for a local peak. 0 = absolute peak.", "3"),
      ("Fraction", "For area and onset latency.", "0.5")])
card("basic_stats_ttest", "t-test", "stats",
     "Compares two conditions with a t-test on the mean amplitude in one channel and one time window.",
     "For a quick and simple comparison.",
     [("Channel", "The channel.", "Cz"), ("Window start / end", "In ms.", "200 / 400"),
      ("Test", "Independent or paired.", "ind")],
     "It has two inputs, IN A and IN B.")
card("cluster_permutation", "Cluster Permutation", "stats",
     "Compares two conditions at every channel and every moment, then groups the nearby "
     "differences into clusters and tests them with permutations (Maris and Oostenveld 2007). "
     "It handles the problem of doing many tests.",
     "When you do not know in advance where and when the effect is.",
     [("p threshold", "The level for a cluster to count.", "0.05"),
      ("n permutations", "How many shuffles. More is slower but more exact.", "1000")],
     "Wire the two conditions into IN A and IN B. Both can come from the same Epoching card.")
card("cohort_collector", "Cohort Collector", "stats",
     "Collects results from many recordings and makes group results: a grand average with a "
     "confidence band, or one number per participant.",
     "At the end of a pipeline you run on a whole dataset.",
     [("Collect", "evoked_group (group ERP figure), scalar_per_subject, or ccsr_group_maps.", ""),
      ("Waves", "Which cards to keep, by title, for example Rare, Frequent.", ""),
      ("Channels", "Channels averaged for the figure.", ""),
      ("Window start / end", "In ms, for the group measures.", "300 / 600"),
      ("Polarity", "positive or negative.", "positive"),
      ("Confidence level", "In %.", "95"),
      ("Leave out", "Participants to leave out, by id or file name.", ""),
      ("Recordings", "This run, or every recording loaded.", "dataset")])

# ------------------------------------------------------------------ sources
card("forward_model", "Forward Model", "sources",
     "Builds a head model: how a source in the brain shows up at each electrode. It uses the "
     "fsaverage template brain.",
     "Before Source Estimate. Wire it into IN B of Source Estimate.",
     [("Template", "The template brain.", "fsaverage"),
      ("Model", "BEM (realistic) or Sphere (fast).", "BEM"),
      ("Spacing", "How many source points: ico5, ico6 or oct6.", ""),
      ("Summary plot", "Draw the head model.", "")],
     "It needs electrode positions that match the template.")
card("source_estimate_loreta", "Source Estimate", "sources",
     "Estimates where on the cortex an ERP comes from, with sLORETA, eLORETA or dSPM.",
     "After Averaging (IN A) and Forward Model (IN B).",
     [("Method", "sLORETA, eLORETA or dSPM.", "sLORETA"),
      ("SNR", "Signal to noise ratio guess. 3 is the usual value.", "3"),
      ("Brain plot", "Draw the brain.", "On")],
     "With a template head and a few dozen electrodes, the result is blurry. Read it as \"roughly here\".")

# ------------------------------------------------------------------ plots
card("topo_monitor", "Topo Monitor", "plots",
     "Draws a map of the head with the value of each electrode.",
     "Next to any card, to see where things happen.",
     [("Test mode", "Show test data when there is nothing to show yet.", "")])
card("psd_monitor", "PSD Monitor", "plots",
     "Shows the spectrum of the signal that comes into it. Useful to tune filters.",
     "Next to a filter: you change the cutoff and you see the effect.",
     [("fmax", "Highest frequency shown.", "50 Hz"), ("Unit", "dB or uV²/Hz.", "dB")])
card("plot_line", "Plot Line", "plots",
     "Draws curves: ERPs, spectra, any line over time or frequency, with a confidence band.",
     "To look at an ERP or compare conditions.",
     [("Channel", "Which channel to show.", ""), ("Confidence band", "Show the band around the mean.", "On"),
      ("Invert Y", "Negative up, like some ERP traditions.", "Off")])
card("plot_heatmap", "Plot Heatmap", "plots",
     "Draws a colour map: epochs by time (like an ERP image), a connectivity matrix, a confusion matrix.",
     "To see every trial at once, or a matrix.",
     [("Channel", "Which channel.", ""), ("Sort by condition", "Group trials by condition.", "Off")])
card("plot_spectrogram", "Plot Spectrogram", "plots",
     "Draws a time-frequency map.",
     "After Morlet TFR, or to look at a channel over time.",
     [("Channel", "Which channel.", "")])
card("classification_report", "Classification Report", "plots",
     "Shows precision, recall and F1 for each class after a model was tested.",
     "After Model Predict.")
card("confusion_matrix", "Confusion Matrix", "plots",
     "Shows how many trials of each class were given each label. The diagonal is what the model got right.",
     "After Model Predict.")
card("evaluation_monitor", "Evaluation Monitor", "plots",
     "Shows the scores of a model (accuracy and others) in one place.",
     "After Model Predict.")
card("model_inspector", "Model Inspector", "plots",
     "Shows what is inside a trained model, for example its spatial patterns.",
     "After Model Fit.")
card("riemann_manifold", "Riemann Manifold", "plots",
     "Shows the covariance matrices of your trials as points, so you can see if the classes are apart.",
     "With the Riemann model.")
card("xdawn_erp", "xDAWN ERP Viewer", "plots",
     "Shows the ERP after the xDAWN spatial filter.",
     "With the xDAWN models.")
card("fbcsp_selection", "FBCSP Selection Viewer", "plots",
     "Shows which frequency bands and filters FBCSP picked.",
     "With the FBCSP model.")

# ------------------------------------------------------------------ export
card("export_data", "Export Data", "export",
     "Saves the data as it is at this point of the pipeline: continuous, epochs or average.",
     "Anywhere you want a copy, for another program or for later.",
     [("Format", "csv, edf, set (EEGLAB) or fif (MNE).", ""),
      ("Path", "Where to save. The default is in your Documents folder.", ""),
      ("Options", "Extra options for the format.", "")])

# ------------------------------------------------------------------ ml
card("label_extractor", "Label Extractor", "ml",
     "Makes the list of answers (labels) from the events of your epochs. For example left hand = 0, right hand = 1. "
     "With 3 or more classes, the model learns all of them.",
     "In every machine learning pipeline, next to Feature Extractor.",
     [("Classes", "The event codes or names of each class.", "1, 2"),
      ("Cutoff", "What to do with other events: Drop other, Map to 0, Map to 1.", "Drop other"),
      ("Auto from file", "Take the classes from the events in the file.", "Off")])
card("feature_extractor", "Feature Extractor", "ml",
     "Turns each epoch into a short list of numbers a model can read: band powers, the raw samples in a row, or Hjorth values.",
     "In a classic machine learning pipeline.",
     [("ML workflow", "general, svm, fbcsp, xdawn or riemann.", "general"),
      ("Feature mode", "bandpower, vectorize or hjorth.", "bandpower"),
      ("Activity / Mobility / Complexity", "The three Hjorth values, for hjorth mode.", "On")])
card("covariance_estimator", "Covariance Estimator", "ml",
     "Computes a covariance matrix for each epoch. This is what Riemann models read.",
     "Before the Riemann model.",
     [("Estimator", "SCM, Ledoit-Wolf, OAS or MCD.", "Ledoit-Wolf"),
      ("Filter Bank", "One matrix per frequency band.", "Off")])
card("train_test_split", "Train / Test Split", "ml",
     "Splits the trials in two groups: one to teach the model, one to test it on trials it never saw.",
     "In every machine learning pipeline.",
     [("Test size", "Share of trials kept for the test.", "0.2"),
      ("Shuffle", "Mix the trials before splitting.", "On")],
     "Never let the test trials touch the training. Scaling and feature picking must learn on the train part only. The cards do this for you.")
card("standard_scaler", "Standard Scaler", "ml",
     "Puts every feature on the same scale (mean 0, spread 1). It learns on the train part only.",
     "Before SVM and most classic models.")
card("svm", "SVM", "ml",
     "A support vector machine. A classic, solid model for small datasets.",
     "With band power or other simple features.",
     [("Kernel", "Linear, RBF or Poly.", "RBF"), ("C", "How hard it tries to fit every trial. Higher can overfit.", "1.0"),
      ("Gamma", "Scale or Auto, for RBF and Poly.", "Scale"),
      ("Probability", "Also give probabilities.", "On"), ("Random state", "Fixed number for repeatable results.", "42")])
card("riemann", "Riemann", "ml",
     "A model that works on covariance matrices with Riemannian geometry (pyriemann). Very good for motor imagery.",
     "After Covariance Estimator.",
     [("Algorithm", "MDM, Tangent+LR, Tangent+SVM or Tangent+LDA (TSLDA).", "MDM"),
      ("Metric", "Riemann, Log-Euclidean or Kullback-Leibler.", "Riemann")])
card("xdawn_spatial_filter", "xDAWN Spatial Filter", "ml",
     "A spatial filter that makes the ERP stand out from the noise (Rivet et al. 2009).",
     "For P300 and other ERP based BCIs.",
     [("Filters", "How many filters to keep.", ""), ("Estimator", "Averaging or LMMSE.", "")])
card("xdawn_classifier", "xDAWN Classifier", "ml",
     "The classifier that goes with xDAWN.",
     "After xDAWN Spatial Filter.",
     [("Classifier", "BLDA (Bayesian LDA) or SVM (Linear).", "")])
card("filter_bank_extractor", "Filter Bank Extractor", "ml",
     "Filters each epoch in several frequency bands, one after the other. FBCSP needs this.",
     "Before FBCSP.",
     [("Bands", "The list of bands.", ""), ("Filter design", "Butterworth, Chebyshev or FIR.", ""),
      ("Filter order", "How steep.", "")])
card("fbcsp", "FBCSP", "ml",
     "Filter Bank Common Spatial Patterns (Ang et al. 2012). It finds the best bands and spatial "
     "filters for motor imagery, then classifies.",
     "For motor imagery.",
     [("Filters", "How many CSP filters per band.", ""), ("Classifier", "Including NBPW, as in the paper.", "")])
card("model_fit", "Model Fit", "ml",
     "Teaches the model on the train trials. Its output is a trained model.",
     "After the model card (SVM, Riemann...) and the train data.")
card("model_predict", "Model Predict", "ml",
     "Uses the trained model to guess the labels of trials.",
     "After Model Fit, on the test trials.",
     [("Data port", "X_test (normal) or X_train.", "X_test")])

# ------------------------------------------------------------------ dl
card("epochs_tensorizer", "Epochs Tensorizer", "dl",
     "Turns the epochs into the array shape a neural network wants.",
     "First card of any deep learning pipeline.")
DL = [
    ("dl_layer_temporal_conv", "Layer: Temporal Conv",
     "Learned filters along time, the same for every electrode. First block of EEGNet and the ConvNets.",
     [("Filters", "How many filters.", "8"), ("Kernel", "Length in samples.", "64"),
      ("Padding", "same or valid.", "same"), ("Bias", "Add a bias.", "Off")]),
    ("dl_layer_spatial_conv", "Layer: Spatial Conv",
     "Mixes the electrodes. Depthwise = one spatial set per temporal filter (EEGNet). Full = all mixed (ConvNets).",
     [("Mode", "depthwise or full.", "depthwise"), ("Depth multiplier", "For depthwise.", "2"),
      ("Filters", "For full.", "40"), ("Max-norm", "Limit on the weights. 0 = off.", "1.0"), ("Bias", "", "Off")]),
    ("dl_layer_separable_conv", "Layer: Separable Conv",
     "A temporal filter per map, then a 1x1 mix of the maps (EEGNet block 2).",
     [("Filters", "", "16"), ("Kernel", "In samples.", "16"), ("Padding", "same or valid.", "same"), ("Bias", "", "Off")]),
    ("dl_layer_batch_norm", "Layer: Batch Norm", "Puts each feature map back on a steady scale during training.",
     [("Momentum", "", "0.1"), ("Epsilon", "", "1e-5")]),
    ("dl_layer_activation", "Layer: Activation", "The non-linear step: ELU, square, log or ReLU.",
     [("Function", "elu, square, log or relu.", "elu")]),
    ("dl_layer_pooling", "Layer: Pooling", "Takes the average or the maximum over a short window. It shortens the signal.",
     [("Mode", "avg or max.", "avg"), ("Window", "In samples.", "4"), ("Stride", "0 = same as the window.", "0")]),
    ("dl_layer_dropout", "Layer: Dropout", "Switches off a random share of units during training, to avoid overfitting.",
     [("Rate", "The share switched off.", "0.5")]),
    ("dl_layer_classifier", "Layer: Classifier", "The last layer. It gives one score per class. Wire it to Neural Net Fit.",
     [("Max-norm", "0 = off.", "0")]),
]
for cid, name, what, st in DL:
    card(cid, name, "dl", what, "Inside a layer stack, between Epochs Tensorizer and Neural Net Fit.", st)
card("neural_net_fit", "Neural Net Fit", "dl",
     "Trains the network you built from layer cards (with PyTorch). It shows the training curves.",
     "At the end of a layer stack.")
card("neural_net_predict", "Neural Net Predict", "dl",
     "Uses the trained network to guess the labels of new trials.",
     "After Neural Net Fit.")

# ------------------------------------------------------------------ other
card("composite", "Composite", "other",
     "Several cards packed into one. It keeps the canvas tidy. You can open it to see and change the cards inside.",
     "For a group of steps you use often, like your usual clean-up.",
     [("Composite", "Which saved composite this card holds.", "")])

# ------------------------------------------------------------------ ai
AI_COMMON = [("Model", "The name of the model to use.", ""),
             ("Thinking effort", "How long it thinks before it answers: low to max.", "high"),
             ("Permissions", "Ask before changes, Allow all changes, or Read only.", "Ask before changes")]
card("ai_claude", "Claude", "ai",
     "Opens a chat with Claude (Anthropic) in the AI tab. It can place cards, change settings, run the pipeline and read the results for you.",
     "When you want help building or understanding a pipeline. Needs an Anthropic API key.", AI_COMMON)
card("ai_chatgpt", "ChatGPT", "ai",
     "Opens a chat with ChatGPT (OpenAI) in the AI tab. Same tools as the other AI cards.",
     "Needs an OpenAI API key.", AI_COMMON)
card("ai_gemini", "Gemini", "ai",
     "Opens a chat with Gemini (Google) in the AI tab. Same tools as the other AI cards.",
     "Needs a Google AI Studio API key.", AI_COMMON)
card("ai_ollama", "Ollama (local)", "ai",
     "Opens a chat with a model that runs on your own computer through Ollama. Free, and nothing leaves your computer.",
     "When you cannot send data to a cloud service. Needs Ollama installed and a model pulled.",
     [("Model", "The Ollama model name.", ""), AI_COMMON[2],
      ("Server address", "Where Ollama listens.", "http://127.0.0.1:11434/v1")],
     "Small local models make more mistakes with the tools than the big cloud ones.")

CARDS = C
