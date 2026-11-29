"""Longer help for each card: how it works, how to use it step by step, an example, common
mistakes, what you see after Run, and a real figure when we have one.

Plain words on purpose. The figures come from a public recording (PhysioNet EEGBCI, subject 1),
made with the same libraries the cards use (MNE-Python), see assets/img/docs/figs/README.md.
"""

M = {}


def more(cid, how, steps=(), example="", mistakes=(), result="", fig=None, fig_caption=""):
    M["signalstudio." + cid] = dict(how=how, steps=list(steps), example=example, mistakes=list(mistakes),
                                    result=result, fig=fig, fig_caption=fig_caption)


# ------------------------------------------------------------------ Data & Events
more("event_read",
     "Most recording systems write a small mark into the file each time something happens: a picture, a sound, "
     "a button press. This card finds those marks and gives them to the next cards. Without it, the cards after it "
     "do not know when anything happened.",
     ["Put it right after the recording card and link them.",
      "Leave Source on embedded if the markers are inside the file. Choose the import option if they are in a separate file.",
      "Press Run. The card lists the codes it found and how many of each."],
     "An EEGLAB .set file with codes 11, 12 and 21: Read Events finds 3 codes, for example 120, 120 and 60 events.",
     ["Putting it after Epoching. It must come before.",
      "Expecting names when the file only has numbers. Use Event Mapper to give names."],
     "A short list of event codes and their counts. Open the recording in the Visualizer to see them as marks.",
     "fig-events-epochs", "Real events in a public recording. Each mark becomes the centre of one epoch later.")
more("event_mapper",
     "It is a translation table. On the left, the codes that are in the file. On the right, the name you want. "
     "Codes you do not list can be dropped. A rule can also say: keep this event only if another event follows it "
     "within a time window. That is how you keep only the trials where the person answered correctly.",
     ["Put it after Read Events.",
      "Open its rules window from the card. You see the events found upstream on the left.",
      "For each code, choose a target class (a name). Several codes can get the same name.",
      "Tick Drop unmapped if you want to remove the events you did not name.",
      "Run, then check the summary: how many events each name got."],
     "Codes 11 and 12 (rare picture, two buttons) both become \"rare\"; codes 21 and 22 become \"frequent\".",
     ["Typing a code that is not in the file. The rules window only shows codes that really exist upstream, so pick from it.",
      "Forgetting that names are case sensitive later in Epoching (\"Rare\" is not \"rare\")."],
     "The events now carry your names. Epoching and Label Extractor can use them.")
more("latency_shifter",
     "The computer writes the marker when it asks the screen to show a picture. The screen shows it a little later, "
     "often 10 to 40 ms. This card moves the markers by the delay you give, so time zero is when the stimulus really appeared.",
     ["Measure or find the delay of your setup (photodiode, or the paper's methods).",
      "Put the card after Event Mapper and before Epoching.",
      "Choose which events to move and type the shift in ms. Positive = later."],
     "ERP CORE used a shift of 26 ms for the screen. Type 26.",
     ["Shifting twice: once here and once in your stimulus program.",
      "Using a negative number by mistake. A late screen needs a positive shift."],
     "Same events, moved in time. The ERP peaks move by the same amount.")
more("concatenate_epochs",
     "Sometimes one session is saved in two files, or you have two branches of epochs. This card puts both sets "
     "of epochs one after the other into one set.",
     ["Make epochs in both branches.",
      "Link the first to IN A and the second to IN B.",
      "Keep Match channels on so both sets must have the same channels."],
     "Run 1 and run 2 of the same participant, 80 epochs each, become one set of 160 epochs.",
     ["Joining sets with different channels. Drop or interpolate first so they match.",
      "Joining sets with different sample rates. Resample first."],
     "One set of epochs with all the trials.")

# ------------------------------------------------------------------ Temporal filters
FILTER_HOW = ("A filter lets some frequencies pass and lowers the others. A slow wave (like sweat drift) is a low "
              "frequency. Muscle noise and the power line are high frequencies. The brain rhythms people study are "
              "mostly between 1 and 40 Hz. ")
more("high_pass",
     FILTER_HOW + "A High Pass keeps what is above the cutoff and removes what is below. It is the card that takes "
     "away the slow wandering of the lines.",
     ["Link it right after the recording, before any Python card.",
      "Set the cutoff: 0.1 Hz for ERPs, 0.5 Hz for most work, 1 Hz before ICA.",
      "Leave Phase on zero-phase so peaks do not move in time.",
      "Watch the result with a PSD Monitor on VIEW OUT, or in the Visualizer."],
     "Cutoff 0.1 Hz, order 2, IIR, zero-phase: the ERP CORE settings.",
     ["A cutoff too high for ERPs (1 Hz or more). It can make slow components like the P3 smaller and even create fake bumps.",
      "Placing it after Resample or Re-reference. It may then be skipped. See how a run works."],
     "The lines stay around zero instead of drifting. On the spectrum, the part below the cutoff drops.")
more("low_pass",
     FILTER_HOW + "A Low Pass keeps what is below the cutoff and removes what is above: muscle noise, the power line, "
     "very fast noise.",
     ["Put it after High Pass and Notch.",
      "Set the cutoff: 30 or 40 Hz for ERPs. Higher if you study gamma.",
      "Check the spectrum: above the cutoff the power should drop a lot."],
     "Cutoff 30 Hz for an ERP study.",
     ["Low-passing at 30 Hz and then studying gamma (above 30 Hz). The gamma is gone.",
      "Expecting a perfect wall at the cutoff. Real filters have a slope; the drop starts a bit before and ends a bit after."],
     "Smoother lines. On the spectrum, power above the cutoff goes far down.",
     "fig-notch-lowpass", "Right side: the same recording before and after a Low Pass at 30 Hz.")
more("band_pass",
     FILTER_HOW + "A Band Pass is a High Pass and a Low Pass at once. It keeps one band only. The presets give the classic bands: "
     "delta 1-4, theta 4-8, alpha 8-13, beta 13-30, gamma above 30 Hz.",
     ["Choose a preset band or type your own edges.",
      "Link it after the cleaning cards.",
      "Use VIEW OUT and a PSD Monitor to check the band."],
     "Alpha (8-13 Hz) before CSP for motor imagery.",
     ["Using a narrow band before ICA or epoching for ERPs. Keep a wide band for cleaning, and narrow it only for the analysis that needs it.",
      "Low edge higher than high edge. Nothing is left."],
     "Only the chosen rhythm stays. The signal looks like a regular wave.")
more("notch",
     "The electricity in the walls makes a hum at exactly 50 Hz (Europe, Asia, Africa) or 60 Hz (the Americas). "
     "A Notch removes a very narrow band around that number and leaves the rest. It can also remove the multiples "
     "(harmonics): 100, 150 Hz...",
     ["Look at the spectrum first. Is there a sharp peak at 50 or 60 Hz?",
      "Set the cutoff to that frequency. Add harmonics if you see peaks at the multiples.",
      "Keep the bandwidth small (1 to 2 Hz)."],
     "A US recording with a peak at 60 Hz: Notch at 60 Hz, 1 harmonic.",
     ["Using 50 Hz on a 60 Hz recording. Look at the spectrum to know.",
      "Adding a notch when a 30 Hz low-pass already removes 50/60 Hz."],
     "The spike at 50 or 60 Hz is gone from the spectrum. A small dip may stay at that exact frequency; that is normal.",
     "fig-notch-lowpass", "Left side: a Notch at 60 Hz removes only the power line peak.")
more("crop",
     "It cuts the recording in time. Everything before Start and after End is thrown away. It is useful when the "
     "first minutes are setup noise, or when you only want one block of the experiment.",
     ["Look at the recording in the Visualizer and note the times you want.",
      "Type Start and End in seconds. A negative End means the end of the file."],
     "Start 30, End -1: drop the first 30 seconds, keep the rest.",
     ["Cropping away the events you need."],
     "A shorter recording. The events outside the window are gone too.")
more("detrend",
     "It removes the straight line (or the slow curve) that best fits each channel. The signal is then centred on "
     "zero. It is gentler than a High Pass and is mostly used on short pieces.",
     ["Choose constant (only the mean), linear (a straight line) or poly (a curve).",
      "For poly, choose how bendy the curve may be."],
     "Linear detrend on 2 s epochs from a stimulation study.",
     ["Using a high polynomial order. It can remove real slow brain activity."],
     "Each channel is centred and its slope is gone.")
more("erplab_filter",
     "ERPLAB (a MATLAB toolbox) filters in a particular way: its own idea of the filter order, MATLAB's filtfilt "
     "edges, and removing the mean first. This card copies those rules so the numbers match ERPLAB sample by sample. "
     "Use it when you must reproduce an ERPLAB analysis exactly.",
     ["Choose highpass, lowpass or bandpass.",
      "Type the cutoffs and the order the paper used (ERPLAB order 2 = 12 dB per octave).",
      "Leave Remove DC first on, like ERPLAB."],
     "ERP CORE: high-pass 0.1 Hz, order 2, before ICA.",
     ["Mixing this card and the High Pass card for the same step."],
     "Filtered data identical to ERPLAB's.")

# ------------------------------------------------------------------ Spatial filters
more("car",
     "Each electrode is always measured against another point, the reference. Common Average Reference uses the "
     "mean of all electrodes as that point. At each moment it computes the mean of all channels and subtracts it "
     "from every channel. What all channels share goes away; what is local stays.",
     ["Put it after the filters and before epoching.",
      "Make sure bad channels are removed or repaired first, or they spoil the mean.",
      "Compare in the Visualizer before and after."],
     "64 channels covering the head: CAR is a good default.",
     ["Using CAR with very few electrodes (8 or less). The mean is then not a good reference.",
      "Keeping a dead channel in the mean."],
     "Each channel changes a little. Shared noise goes down.",
     "fig-car", "The same channels before and after CAR, same scale.")
more("reref",
     "Same idea as CAR, but you choose the reference: one electrode (like Cz), the mean of a few (like the two "
     "mastoids, TP9 and TP10), the average of all, or REST.",
     ["Pick the mode.",
      "Type the channel names, separated by commas.",
      "Place it after the native filters."],
     "Mode list, channels TP9,TP10: the classic linked mastoid reference.",
     ["Typing a name that is not in the recording. Check the names in the Visualizer.",
      "Putting it before High Pass. Native filters run first anyway, so a filter after this card can be skipped."],
     "Every channel is now relative to the new reference. The reference channels themselves become close to zero.")
more("bipolar",
     "A bipolar channel is one contact minus the next one. It shows what happens between the two, and removes what "
     "both share. It is the usual view in clinical EEG and for intracranial contacts on the same shaft.",
     ["Place it after the filters.", "Choose how neighbours are paired.", "Run and look at the new channel names (like A1-A2)."],
     "sEEG shaft with contacts A1 to A8 becomes A1-A2, A2-A3, ... A7-A8.",
     ["Pairing contacts that are not neighbours."],
     "Fewer channels, named after the two contacts.")
more("csd",
     "Current source density (the surface Laplacian) looks at each electrode compared to its close neighbours. The "
     "maps become sharper and the reference no longer matters. It needs the electrode positions.",
     ["Make sure the recording has positions (a montage).", "Put it after the filters.", "Keep the default lambda first."],
     "64 channels, lambda 1e-5, m = 4.",
     ["Using it with few electrodes. It needs a dense cap to work well.",
      "Reading the values as µV. CSD values are in other units (µV per m²)."],
     "Sharper head maps; neighbouring channels look less alike.")
more("drop_channels",
     "Some channels are not brain: eye channels, heart (ECG), a status channel, or electrodes that were not "
     "connected. This card removes the ones you list, or keeps only the ones you list.",
     ["Look at the channel names in the Visualizer.", "Choose drop or pick.", "Type the names, separated by commas."],
     "Mode drop, list: ECG, Status.",
     ["Dropping eye channels before ICA when ICA uses them to find blinks. Drop them after ICA."],
     "The listed channels are gone from every next card.")
more("manual_interpolation",
     "If one electrode was bad (flat or very noisy), you can rebuild it from its neighbours. The card uses spherical "
     "splines, the same as MNE and EEGLAB.",
     ["Find the bad channel in the Visualizer.", "Add its name to the list.", "Run. The channel now looks like its neighbours."],
     "Bad: T7. After interpolation T7 is the weighted mean of nearby electrodes.",
     ["Interpolating many channels next to each other. There is not enough information left.",
      "Interpolating without positions."],
     "The bad channel looks normal again.")
more("channel_operations",
     "You write small equations to make new channels, like ERPLAB's channel operations. Each line makes one channel. "
     "You can subtract, average, rename.",
     ["Write one equation per line, or paste an ERPLAB equation file, or give its path.",
      "Use the label part to name the new channel."],
     "nch1 = ch1 - (ch29+ch30)/2 Label FP1   (FP1 re-referenced to the mean of two mastoids)",
     ["Mixing up channel numbers (ch1) and names. Numbers count from 1 in the order of the file."],
     "The new channels, with your names.")

# ------------------------------------------------------------------ Artifacts
more("ica",
     "Independent Component Analysis looks for a few hidden sources that, mixed together, make your channels. "
     "A blink is one such source: it is strong at the front and has a typical shape. Once the sources are found, "
     "you remove the bad ones and rebuild the channels without them. You keep all your data, minus the blinks.",
     ["Filter first (the card fits ICA on a 1 Hz high-passed copy by itself).",
      "Run once. Look at the components: their maps, their time courses, and the ICLabel guess (eye, muscle, brain...).",
      "Let the card pick the eye components automatically, or type the numbers to remove.",
      "Run again and compare Fp1 before and after."],
     "64 channels, 20 components, Picard: component 0 follows the blinks closely and is removed.",
     ["Removing too many components. Each one also carries some brain signal.",
      "Running ICA on very short recordings. It needs many minutes of data to work well.",
      "Changing the seed and expecting the same components. Keep the seed fixed."],
     "The blinks are gone from the front channels; the rest looks the same.",
     "fig-ica", "Fp1 before and after removing one ICA component. The tall spikes were blinks.")
more("ica_from_file",
     "If a study shares its ICA (in EEGLAB .set files), you can apply exactly the same ICA to the same data. A new "
     "ICA run would give slightly different components, so this is the only way to match a paper sample by sample.",
     ["Put the ICA files next to your data, or give their folder.",
      "In the file setting, {dir}, {name} and {subject} are replaced for each recording.",
      "List the components to remove (numbers from 1), or give a table with one line per participant."],
     "ERP CORE shares {name}_ica.set files and a table of the components to remove.",
     ["Numbering from 0. This card counts from 1, like EEGLAB."],
     "Data cleaned exactly like in the paper.")
more("asr",
     "Artifact Subspace Reconstruction first learns what clean data looks like, from the calmest parts of the "
     "recording. Then it slides along the signal. When a short moment is far from that clean picture, it rebuilds "
     "that moment from the clean model.",
     ["Put it after the High Pass (ASR needs a high-passed signal).", "Start with a cutoff of 20. Lower values clean more but also remove more brain signal."],
     "Mobile EEG while walking: cutoff 20.",
     ["A cutoff of 5 or less on normal lab data. It removes real activity."],
     "Short bursts of noise are flattened. Calm parts stay the same.")
more("prep",
     "PREP is a full early clean-up made for large datasets: it removes line noise, finds bad channels several "
     "ways (flat, noisy, uncorrelated, RANSAC), repairs them, and sets a robust average reference.",
     ["Set the line frequency (50 or 60).", "Leave RANSAC on unless it is too slow.", "Run once and read which channels it repaired."],
     "A 64-channel open dataset with 200 participants.",
     ["Running PREP and then CAR again. PREP already sets an average reference."],
     "Clean continuous data with an average reference, and a list of the repaired channels.")
more("wavelet_threshold",
     "The signal is split into wavelet pieces at several time scales. Very large pieces are usually artifacts, so "
     "they are shrunk. This is the method of HAPPE, made for infant and other short, noisy recordings where you "
     "cannot drop data.",
     ["Keep coif4 and universal.", "Leave levels on 0 (automatic)."],
     "A 3-minute infant recording.",
     ["Using it on long clean adult data where ICA works better."],
     "Large artifacts are reduced, the rest is mostly unchanged.")
more("resample",
     "It changes how many samples per second the data has. Lowering it (for example from 1000 to 250 Hz) makes every "
     "next card faster and the files smaller. It filters before, so nothing folds back.",
     ["Place it after the native filters.", "Choose a target rate at least 3 times the highest frequency you study."],
     "1000 Hz recording, ERP study up to 30 Hz: resample to 250 Hz.",
     ["A target rate too low. At 100 Hz you cannot see anything above 50 Hz.",
      "Placing it before a High Pass. The filter may then be skipped."],
     "The same signal with fewer samples. The Console says the new rate.")

# ------------------------------------------------------------------ Epoching & Rejection
more("epoching",
     "Epoching cuts the continuous recording into small pieces, one around each event. Each piece starts a bit "
     "before the event (tmin) and ends a bit after (tmax). All pieces have the same length, so they can be "
     "averaged and compared.",
     ["Make sure Read Events is before it.",
      "Set tmin (negative = before the event) and tmax.",
      "Turn on the baseline if you want each epoch to start around zero, and set its window.",
      "Leave drop bad on so epochs touching BAD parts are dropped."],
     "ERP study: tmin -0.2 s, tmax 0.8 s, baseline -0.2 to 0 s.",
     ["Epochs too short for later filters or wavelets: add some room at both ends.",
      "A baseline window that is not inside the epoch.",
      "Event names that do not match (after Event Mapper, use the new names)."],
     "A set of epochs. The Console says how many per event.",
     "fig-events-epochs", "Each event (line) gets one epoch (shaded).")
more("fixed_length_epochs",
     "For recordings without events (rest, sleep), this card cuts the data into pieces of the same length, one after "
     "the other, so you can treat them like trials.",
     ["Choose the length (2 to 4 s is common for spectra).", "Add overlap if you want more pieces."],
     "5 minutes of rest, 2 s pieces, no overlap: 150 epochs.",
     ["Very short pieces for low frequencies. To see 1 Hz you need pieces of at least 2 s."],
     "A set of equal epochs.")
more("baseline_correction",
     "For each epoch and each channel, the card takes the mean of the baseline window (just before the event) and "
     "subtracts it. All epochs then start around zero, so you compare what happens after the event.",
     ["Set the window, usually from -0.2 to 0 s.", "Keep mode mean for ERPs. Other modes are for power."],
     "Window -0.2 to 0 s, mode mean.",
     ["Doing a baseline twice (here and in Epoching). Once is enough."],
     "Epochs shifted so the baseline part is at zero.")
more("mne_threshold",
     "For each epoch, the card looks at the distance between the highest and the lowest point of each channel (peak "
     "to peak). If it is bigger than your limit, the epoch is dropped. It also drops channels that are almost flat. "
     "Simple, fast, easy to explain in a paper.",
     ["Put it after Epoching.", "Start at 150 µV for EEG (100 µV with a moving window, like ERPLAB).",
      "Run and look how many epochs were dropped. If more than about 25%, check your cleaning first."],
     "Peak EEG 100 µV, moving window 200 ms, step 100 ms.",
     ["A limit so low that most epochs go. Fix the cause (blinks: use ICA) instead.",
      "Forgetting the unit: the values are in microvolts."],
     "Fewer epochs. The Console lists how many were dropped and why.",
     "fig-threshold", "Each bar is one epoch. Orange ones go over the limit and are dropped.")
more("autoreject",
     "AutoReject learns a limit for each channel by itself, using part of your data to test the other part (cross "
     "validation). Then, in each epoch, it repairs a few bad channels by interpolation, and drops the epoch only if "
     "too many channels are bad.",
     ["Put it after Epoching.", "Keep the defaults for a first try.", "Fix random_state so you get the same result again."],
     "Defaults: consensus 0.5, n_interp [1, 4, 8], 10 folds.",
     ["Running it on hundreds of files without testing on one first. It is slow."],
     "Cleaner epochs, some repaired channels, a few dropped epochs.")
more("faster",
     "FASTER uses simple statistics. For each channel, each epoch, and each channel inside each epoch, it computes "
     "a few numbers (variance, correlation, Hurst exponent...). Anything more than 3 standard deviations from the "
     "others is called bad.",
     ["Put it after Epoching.", "Keep |z| at 3.", "Turn off the steps you do not want."],
     "Default settings on 64-channel ERP data.",
     ["Lowering |z| to 1.5. It will call many normal things bad."],
     "A list of bad channels and epochs, removed or repaired.")
more("erplab_artifact_detection",
     "It runs ERPLAB's artifact tests on the epochs with ERPLAB's own rules, so the same epochs are marked as in "
     "ERPLAB. It can use different limits for each participant, read from a table.",
     ["Write one test per line, like moving_window threshold=100 window=-200,800 size=200 step=100.",
      "If the paper used per-participant limits, paste the table."],
     "ERP CORE P3: moving window on the eye channels and step test on all.",
     ["Mixing ms and s: ERPLAB tests use ms."],
     "Epochs marked exactly like in ERPLAB.")

# ------------------------------------------------------------------ ERP
more("averaging",
     "The brain's answer to one picture is small and hidden in noise. If you show the picture 100 times and average "
     "the 100 epochs, the noise (which is random) cancels out and the answer (which is always at the same time) stays. "
     "That average is the ERP.",
     ["Put it after the rejection cards.", "Choose the condition (event name).", "Keep clean epochs on."],
     "Condition \"rare\" in an oddball task: the P3 appears around 300-600 ms at Pz.",
     ["Too few epochs: under about 30, the ERP is still noisy.",
      "Comparing conditions with very different numbers of epochs."],
     "One curve per channel, with small head maps on top (joint plot).",
     "fig-averaging", "Grey: single epochs. Black: their average.")
more("erp_measure",
     "It turns an ERP into one number, the way papers report it: the mean voltage in a time window, the peak, the "
     "latency where half the area is reached, or the onset. It can also measure a difference wave (A minus B) or a "
     "lateralized wave (contra minus ipsi).",
     ["Choose the condition (and the one to subtract, if any).", "Choose channel(s) and the time window in ms.",
      "Choose the measure. Use Rules = erplab to match ERPLAB numbers."],
     "P3: condition rare minus frequent, Pz, 300 to 600 ms, mean amplitude.",
     ["Choosing the window after looking at your own effect. Decide it before, from the literature."],
     "A number per recording in the Console and in the card, ready for a table.")

# ------------------------------------------------------------------ Frequency
more("psd_welch",
     "Welch's method cuts the signal into overlapping pieces, computes the frequency content of each, and averages "
     "them. The result is the power spectrum: how strong each frequency is.",
     ["Put it after epoching (or on the continuous signal).", "Keep fmax at 40 or 50 Hz for most work.",
      "Choose a longer n_fft for finer frequency steps."],
     "fmin 1, fmax 40, n_fft 2 s worth of samples.",
     ["Pieces too short to see low frequencies."],
     "A curve that goes down with frequency, with bumps where rhythms are.",
     "fig-psd", "A real spectrum: power falls with frequency, a small bump at alpha.")
more("psd_multitaper",
     "Instead of averaging many pieces, multitaper looks at the whole piece through several slightly different "
     "windows (tapers) and averages those. It is steadier on short data.",
     ["Set bandwidth: bigger = smoother but less detail."],
     "Bandwidth 4 Hz on 1 s epochs.", [], "A smooth spectrum.")
more("band_power",
     "It adds up the power inside each classic band (delta, theta, alpha, beta, gamma) for each channel. Relative "
     "mode divides by the total, so you get a share in percent. It can also give an asymmetry index between left and "
     "right channels.",
     ["Check the band edges match your paper.", "Choose relative or absolute.",
      "For asymmetry, give the left and right channel lists (like F3 and F4)."],
     "Frontal alpha asymmetry: index ln(R)-ln(L), left F3, right F4.",
     ["Comparing absolute power between people with very different head shapes or caps. Relative power is safer."],
     "A table: one value per band and per channel, and a head map.")
more("specparam",
     "A spectrum is made of two things: a smooth background that goes down with frequency (the 1/f part), and peaks on "
     "top of it (the real rhythms, like alpha). This card separates them. You get the background's slope and offset, and "
     "for each peak its frequency, height and width.",
     ["Use Welch settings that give a clean spectrum (2 s windows).", "Fit between 1 and 40 Hz.",
      "Keep the number of peaks small (up to 6)."],
     "Occipital channels at rest: a peak at about 10 Hz on a 1/f background.",
     ["Reading a change in the background as a change in alpha. That is why this card exists."],
     "The background and the peaks, and a table of their values.",
     "fig-specparam", "The spectrum split into a smooth background and peaks.")
more("morlet_tfr",
     "A wavelet is a short wave. Sliding wavelets of different frequencies along each epoch shows how strong each "
     "frequency is at each moment. With a baseline, you see the change from before the event: rhythms that go down "
     "(blue) or up (red).",
     ["Put it after Epoching. Keep epochs long enough.", "Choose the frequency range.",
      "Choose a baseline (percent or dB) before the event."],
     "4-40 Hz, cycles = frequency / 2, baseline -0.5 to -0.1 s in percent.",
     ["Epochs too short: low frequencies need long wavelets.",
      "Reading single red or blue spots as real. Look for patterns that last and repeat."],
     "A coloured map: time to the right, frequency up.",
     "fig-tfr", "Imagined right-hand movement: power around 8-17 Hz drops over the left motor area. With only 22 trials and no statistics, the small red and blue spots elsewhere are mostly noise.")
more("cohort_collector",
     "Most cards work on one recording. Cohort Collector waits for the pipeline to run on many recordings, then "
     "gathers the results: a grand average ERP with its confidence band, or one number per participant for "
     "statistics.",
     ["Load all the recordings.", "Put the card at the end of the pipeline.", "Choose what to collect and the window."],
     "ERP CORE: 34 participants, grand average at Pz with a 95% confidence band.",
     ["Forgetting to leave out the participants a paper excluded."],
     "A group figure and a table.")

# ------------------------------------------------------------------ Source
more("forward_model",
     "Before guessing where a signal comes from, the app needs to know how a source in the brain spreads to the "
     "scalp. That is the head model. This card builds it from the standard fsaverage brain.",
     ["Make sure the electrode names match a standard montage.", "Choose BEM (realistic) or Sphere (fast)."],
     "BEM, ico5, fsaverage.", ["Using it with unnamed or custom electrodes."],
     "A head model, passed to Source Estimate.")
more("source_estimate_loreta",
     "From the scalp ERP and the head model, it estimates which places on the cortex are active. There are many "
     "possible answers; sLORETA, eLORETA and dSPM each choose the smoothest likely one in a different way.",
     ["Link Averaging to IN A and Forward Model to IN B.", "Keep SNR at 3 for averaged ERPs."],
     "sLORETA on a P3 average.",
     ["Reading the result as a precise location. With a template head it is approximate."],
     "A brain picture with the active areas.")

# ------------------------------------------------------------------ Connectivity
more("functional_connectivity",
     "Two electrodes are \"connected\" here when their waves keep a steady timing with each other. Many measures "
     "exist; wPLI ignores links with zero delay, which are often just the same source seen by two electrodes.",
     ["Put it after Epoching.", "Choose the band and the measure.", "Add surrogates if you want p-values."],
     "wPLI in alpha (8-13 Hz) on resting epochs.",
     ["Using coherence and calling it brain connectivity: nearby electrodes always look linked."],
     "A matrix with one square per pair, and a chord plot.",
     "fig-connectivity", "wPLI in the alpha band between 12 electrodes.")

# ------------------------------------------------------------------ Statistics
more("basic_stats_ttest",
     "It takes the mean voltage in one window and one channel for each epoch, in two conditions, and compares them "
     "with a t-test. Paired if the same epochs are measured twice, independent otherwise.",
     ["Make two branches (A and B) and link them to IN A and IN B.", "Choose the channel and the window."],
     "Cz, 200-400 ms, rare vs frequent.",
     ["Testing many windows and channels and reporting only the best one."],
     "t, p and the means in the Console.")
more("cluster_permutation",
     "It tests every channel and time point, then joins neighbouring points that pass into clusters. To know if a "
     "cluster is real, it shuffles the condition labels many times and sees how big clusters get by chance.",
     ["Link the two conditions to IN A and IN B.", "Keep 1000 permutations or more for a paper."],
     "Rare vs frequent, all channels, 0-800 ms.",
     ["Reading the cluster's edges as the exact start and end of the effect. The test is about the cluster as a whole."],
     "The significant clusters, with their time, channels and p-value.")

# ------------------------------------------------------------------ Export
more("export_data",
     "It writes the data, as it is at this point of the pipeline, to a file. You can put it in the middle of a "
     "pipeline to save an intermediate step.",
     ["Choose the format.", "Choose the path (default: your Documents folder)."],
     "FIF after cleaning, to open in MNE-Python later.",
     ["Saving to a folder you cannot write to."],
     "A file on disk. The Console says where.")

# ------------------------------------------------------------------ Machine learning
more("label_extractor",
     "A model needs the right answer for each epoch. This card reads it from the epoch's event: for example "
     "left fist = class 0, right fist = class 1.",
     ["Type the event codes or names of each class.", "Choose what to do with other events."],
     "Classes T1, T2 for EEGBCI motor imagery.", ["Listing a class that has no epochs."],
     "A list of labels (TARGET OUT).")
more("feature_extractor",
     "Turns each epoch into a short row of numbers: band powers per channel, all samples in a row, or Hjorth "
     "values (activity, mobility, complexity).",
     ["Pick the feature mode.", "Link DATA to Train / Test Split."],
     "Bandpower mode for an SVM.", [], "A table, one row per epoch.")
more("covariance_estimator",
     "For each epoch, it computes how each pair of channels varies together. These matrices are what Riemannian models use.",
     ["Keep Ledoit-Wolf: it is stable with few samples."], "", [], "One matrix per epoch.")
more("train_test_split",
     "Keeps part of the trials aside. The model learns on the rest and is tested on these.",
     ["Keep 20% for the test.", "Keep shuffle on."], "", [], "Two sets: train and test.")
more("standard_scaler",
     "Puts each feature on the same scale. Learned on the train set only, then applied to the test set.",
     [], "", [], "Scaled features.")
more("svm", "A support vector machine draws the best border between the classes.", [], "", [], "A model recipe (MODEL OUT).")
more("riemann", "Classifies covariance matrices using their geometry. Strong for motor imagery.", [], "", [], "A model recipe.")
more("fbcsp", "Finds the best frequency bands and spatial filters for motor imagery, then classifies.", [], "", [], "A model recipe.")
more("model_fit", "Trains the model recipe on the train data and labels.", [], "", [], "A trained model.")
more("model_predict", "Uses the trained model on the test data.", [], "", [], "Predicted labels.")
more("confusion_matrix",
     "A table of true class against predicted class. The diagonal is correct.", [], "", [],
     "A coloured table with counts.", "fig-confusion", "A real result: CSP and LDA on imagined left and right fist.")

# ------------------------------------------------------------------ the rest, shorter
for _cid, _how, _res in [
    ("covariance_estimator", "For each epoch it measures how each pair of channels goes up and down together. That gives one square table (a matrix) per epoch. Riemannian models work on these tables.", "One matrix per epoch, on DATA OUT."),
    ("xdawn_spatial_filter", "It learns a few mixes of channels where the ERP is strong and the noise is weak, using the training trials only.", "Filtered epochs, on DATA OUT."),
    ("xdawn_classifier", "It is the model recipe that goes after xDAWN: Bayesian LDA, as in the original paper, or a linear SVM.", "A model recipe on MODEL OUT."),
    ("filter_bank_extractor", "It filters each epoch in several bands, one after the other (for example 4-8, 8-12, ... 36-40 Hz), so FBCSP can look in each band.", "Band-filtered epochs on DATA OUT."),
    ("classification_report", "For each class it shows precision (when the model says this class, how often it is right), recall (how many of this class it finds) and F1 (a mix of both).", "A small table per class."),
    ("evaluation_monitor", "It gathers the scores of the model in one view: accuracy and the other measures.", "A summary of the scores."),
    ("model_inspector", "It shows what the trained model learned, for example the spatial patterns of CSP or xDAWN as head maps.", "Head maps or weights of the model."),
    ("riemann_manifold", "It draws each trial's covariance matrix as a point. If the points of the two classes form two separate clouds, the model has an easy job.", "A scatter of points, coloured by class."),
    ("xdawn_erp", "It shows the ERP of each class after the xDAWN filter. The target ERP should stand out.", "ERP curves per class."),
    ("fbcsp_selection", "It shows which bands and filters FBCSP kept as the most useful.", "A chart of the chosen bands."),
    ("epochs_tensorizer", "A neural network wants a block of numbers with a fixed shape: trials x channels x samples. This card makes that block from your epochs.", "A tensor on DATA OUT."),
    ("neural_net_fit", "It trains the network you built from layer cards, epoch after epoch (here epoch means one pass over the training data), and shows the loss and accuracy curves.", "Training curves, and a trained network on MODEL OUT."),
    ("neural_net_predict", "It runs the trained network on new trials and gives a class for each.", "Predicted labels on TARGET OUT."),
    ("composite", "A composite hides several cards inside one. When the pipeline runs, the cards inside run as if they were on the canvas.", "The same result as the cards it holds."),
    ("topo_monitor", "It draws the head seen from above, with a colour for the value at each electrode, filled in between them.", "A head map."),
    ("psd_monitor", "It computes the spectrum of what comes into its VIEW IN, live, so you can tune a filter and see the effect at once.", "A spectrum."),
    ("plot_line", "It draws one or more curves, for example ERPs of two conditions, with a confidence band.", "A line plot. Right-click to export it."),
    ("plot_heatmap", "It draws values as colours on a grid: trials by time, or channel by channel.", "A colour map."),
    ("plot_spectrogram", "It draws power over time and frequency for one channel.", "A time-frequency picture."),
    ("label_extractor", "A model needs the answer for each epoch. This card reads it from the event of each epoch.", "Labels on TARGET OUT."),
]:
    if "signalstudio." + _cid not in M:
        more(_cid, _how, result=_res)

for _cid in ("dl_layer_temporal_conv", "dl_layer_spatial_conv", "dl_layer_separable_conv", "dl_layer_batch_norm",
             "dl_layer_activation", "dl_layer_pooling", "dl_layer_dropout", "dl_layer_classifier"):
    more(_cid,
         "Layer cards are the pieces of a neural network. You stack them with MODEL wires, from the first layer to the "
         "Classifier, then into Neural Net Fit. The Model Library can place EEGNet, ShallowConvNet or DeepConvNet already "
         "built from these cards, so you can open them and see each layer.",
         ["Start from a model in the Model Library rather than from zero.",
          "Change one layer at a time and compare the scores.",
          "Keep the last card a Classifier."],
         "EEGNet from layers: Temporal Conv (8 filters, 64 samples), Batch Norm, Spatial Conv (depthwise x2), Batch Norm, "
         "Activation (elu), Pooling (4), Dropout (0.5), Separable Conv (16), Batch Norm, Activation, Pooling (8), Dropout, Classifier.",
         ["A kernel longer than the epoch.", "Forgetting Dropout with small datasets."],
         "Nothing on its own: the layer is used when Neural Net Fit trains the network.")

for _cid, _name in (("ai_claude", "Claude"), ("ai_chatgpt", "ChatGPT"), ("ai_gemini", "Gemini"), ("ai_ollama", "Ollama")):
    more(_cid,
         f"The card itself does nothing to your data and has no wires. It opens the AI tab and connects it to {_name}. "
         "The assistant can then read your canvas, place and wire cards, change settings, run the pipeline and read the "
         "results, using the same actions you use. With \"Ask before changes\", it asks you before each change.",
         ["Drag the card from the AI Assistants folder.",
          "Paste your API key when asked (not for Ollama).",
          "Keep Permissions on Ask before changes at first.",
          "Ask simple, precise things, one at a time."],
         "\"Add a band-pass 1-40 Hz after the recording, epochs from -0.2 to 0.8 s around the events, then average.\"",
         ["Trusting the result without looking at the cards it placed.", "Sending private data to a cloud model when your rules forbid it."],
         "A chat in the AI tab, and the changes it made on the canvas.")
