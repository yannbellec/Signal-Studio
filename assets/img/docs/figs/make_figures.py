"""Real EEG figures for the docs, round 2. PhysioNet EEGBCI subject 1: run 3 (real fist movements)
and runs 4, 8, 12 (imagined fist movements). matplotlib only, Okabe-Ito colours, white background.
usage: python figs4.py S001R03.edf OUTDIR EEGBCI_DIR"""
import sys, pathlib, warnings, glob
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import mne

warnings.filterwarnings("ignore")
mne.set_log_level("ERROR")
OUT = pathlib.Path(sys.argv[2]); OUT.mkdir(parents=True, exist_ok=True)
OK = ("#0072B2", "#D55E00", "#009E73", "#CC79A7", "#E69F00", "#56B4E9", "#F0E442", "#000000")
plt.rcParams.update({"font.size": 9, "axes.titlesize": 10, "axes.spines.top": False, "axes.spines.right": False,
                     "savefig.dpi": 150})

raw0 = mne.io.read_raw_edf(sys.argv[1], preload=True)
mne.datasets.eegbci.standardize(raw0); raw0.set_montage("standard_1005")
sf = raw0.info["sfreq"]
ev, evid = mne.events_from_annotations(raw0)
names = {v: k for k, v in evid.items()}
filt = raw0.copy().filter(1, 40)
ONLY = set(sys.argv[4].split(",")) if len(sys.argv) > 4 else None


def want(n):
    return ONLY is None or n in ONLY


def save(fig, name):
    for ext in ("png", "svg"):
        fig.savefig(OUT / f"{name}.{ext}", bbox_inches="tight", facecolor="white")
    plt.close(fig); print("saved", name)


def trace(ax, raw, chans, t0, t1, color, offset):
    a, b = int(t0 * sf), int(t1 * sf); t = np.arange(a, b) / sf
    for i, ch in enumerate(chans):
        y = raw.get_data(picks=[ch])[0, a:b] * 1e6
        ax.plot(t, y - y.mean() - i * offset, color=color, lw=0.9)
    ax.set_yticks([-i * offset for i in range(len(chans))], chans); ax.set_xlabel("time (s)")


def psd_db(raw, fmax=79):
    p = raw.compute_psd(method="welch", fmin=1, fmax=fmax, n_fft=int(2 * sf))
    return p.freqs, 10 * np.log10(p.get_data().mean(0) * 1e12)


if want("car"):
    car = filt.copy().set_eeg_reference("average")
    chans = ["F3", "C3", "O1"]; off = 150
    fig, axs = plt.subplots(1, 2, figsize=(9, 3.4), sharey=True)
    for ax, r_, col, ttl in [(axs[0], filt, "black", "As recorded"),
                             (axs[1], car, OK[2], "After CAR (mean of the 64 channels removed)")]:
        trace(ax, r_, chans, 40, 46, col, off); ax.set_title(ttl); ax.yaxis.set_tick_params(labelleft=True)
    axs[1].plot([46.2, 46.2], [-2.6 * off, -2.6 * off + 100], color="black", lw=2, clip_on=False)
    axs[1].text(46.3, -2.6 * off + 35, "100 µV", fontsize=8)
    fig.suptitle("Same 6 seconds, same scale: the reference changes what each channel shows", fontsize=10, y=1.03)
    save(fig, "fig-car")

if want("events"):
    f30 = raw0.copy().filter(1, 30)
    fig, ax = plt.subplots(figsize=(9, 2.9))
    a, b = int(2 * sf), int(15 * sf); t = np.arange(a, b) / sf
    y = f30.get_data(picks=["C3"])[0, a:b] * 1e6
    ax.plot(t, y, color="black", lw=0.7)
    lab = {"T0": "rest", "T1": "left fist", "T2": "right fist"}
    for s_, _, c in ev:
        tt = s_ / sf
        if not 2.5 <= tt <= 12.6:
            continue
        n = names[c]; col = {"T0": "#555555", "T1": OK[0], "T2": OK[1]}[n]
        ax.axvspan(tt - 0.5, tt + 2.0, color=col, alpha=0.12, lw=0)
        ax.axvline(tt, color=col, lw=2.0)
        ax.text(tt, 1.03, lab[n], color=col, fontsize=9, transform=ax.get_xaxis_transform(), ha="center", va="bottom")
    lim = np.percentile(abs(y), 99.7) * 1.1; ax.set_ylim(-lim, lim)
    ax.set_xlabel("time in the recording (s)"); ax.set_ylabel("C3 (µV)")
    ax.set_title("Each event (vertical line) gets one epoch (shaded): from 0.5 s before to 2 s after it", pad=20)
    save(fig, "fig-events-epochs")

ep = mne.Epochs(filt, ev, {"T1": evid["T1"], "T2": evid["T2"]}, tmin=-0.5, tmax=2.0, baseline=(-0.5, 0), preload=True)

if want("threshold"):
    ptp = np.ptp(ep.get_data(picks="eeg"), axis=2).max(1) * 1e6
    thr = 500; bad = ptp > thr
    fig, ax = plt.subplots(figsize=(6.8, 3.0))
    ax.bar(np.where(~bad)[0], ptp[~bad], color="#999999", label="kept")
    ax.bar(np.where(bad)[0], ptp[bad], color=OK[1], hatch="//", edgecolor="white", label="dropped")
    ax.axhline(thr, color="black", lw=1.0, ls=(0, (2.0, 1.4))); ax.text(-0.5, thr + 20, "threshold 500 µV", fontsize=8)
    ax.set_xlabel("epoch number"); ax.set_ylabel("largest peak-to-peak\nover all channels (µV)")
    ax.legend(frameon=False, fontsize=8, loc="upper left", bbox_to_anchor=(0.0, 0.9))
    ax.set_title(f"{int(bad.sum())} of {len(ptp)} epochs go over 500 µV and are dropped")
    save(fig, "fig-threshold")

if want("averaging"):
    x = ep.get_data(picks=["C4"])[:, 0] * 1e6; t = ep.times
    m = x.mean(0); se = x.std(0, ddof=1) / np.sqrt(len(x))
    fig, ax = plt.subplots(figsize=(6.8, 3.4))
    for yy in x:
        ax.plot(t, yy, color="#cccccc", lw=0.6)
    ax.fill_between(t, m - 1.96 * se, m + 1.96 * se, color=OK[0], alpha=0.45, lw=0, zorder=3)
    ax.plot(t, m, color="black", lw=2.2, zorder=4)
    ax.text(1.02, 0.40, f"grey: the {len(x)} single epochs", fontsize=8, color="#777777", transform=ax.transAxes)  # grey
    ax.text(1.02, 0.18, "black: their average\nblue band: 95% CI\nof the average", fontsize=8, transform=ax.transAxes)
    ax.axvline(0, color="#666666", lw=1.0, ls=(0, (2.0, 1.4)))
    ax.text(0.03, 0.95, "movement cue", fontsize=8, color="#444444", transform=ax.get_xaxis_transform())
    ax.set_xlabel("time from the movement cue (s)"); ax.set_ylabel("C4 (µV)")
    ax.set_title(f"Single epochs swing widely; the average of {len(x)} stays within about ±30 µV")
    save(fig, "fig-averaging")

if want("ica"):
    ica = mne.preprocessing.ICA(n_components=20, method="picard", random_state=42, max_iter=500).fit(filt)
    src = ica.get_sources(filt).get_data(); fp = filt.get_data(picks=["Fp1"])[0]
    r = [abs(np.corrcoef(s_, fp)[0, 1]) for s_ in src]; blink = int(np.argmax(r))
    clean = ica.apply(filt.copy(), exclude=[blink])
    fig, axs = plt.subplots(2, 1, figsize=(9, 4.0), sharex=True, sharey=True)
    a, b = 0, int(60 * sf); t = np.arange(a, b) / sf
    axs[0].plot(t, filt.get_data(picks=["Fp1"])[0, a:b] * 1e6, color="black", lw=0.8)
    axs[0].set_title("Fp1 before ICA: the tall spikes are eye blinks", loc="left")
    axs[1].plot(t, clean.get_data(picks=["Fp1"])[0, a:b] * 1e6, color=OK[0], lw=0.8)
    axs[1].set_title(f"Fp1 after removing one component, the one that looks most like Fp1 (r = {r[blink]:.2f})", loc="left")
    for a_ in axs:
        a_.set_ylabel("µV")
    axs[1].set_xlabel("time (s)"); fig.tight_layout(); save(fig, "fig-ica")

if want("notch"):
    f, pb = psd_db(raw0); _, pn = psd_db(raw0.copy().notch_filter(60)); _, pl = psd_db(raw0.copy().filter(None, 30))
    fig, axs = plt.subplots(1, 2, figsize=(9, 3.3), sharey=True)
    axs[0].plot(f, pn, color=OK[1], lw=2.0, label="after Notch at 60 Hz")
    axs[0].plot(f, pb, color="black", lw=0.9, ls=(0, (2.0, 1.4)), label="before")
    axs[0].annotate("power line peak, 60 Hz", xy=(60, pb[np.argmin(abs(f - 60))]), xytext=(22, pb.max() - 5),
                    arrowprops=dict(arrowstyle="->", color="#555555"), fontsize=8)
    axs[0].set_title("Notch: only 60 Hz goes down"); axs[0].legend(frameon=False, fontsize=8, loc="lower left")
    axs[1].plot(f, pb, color="black", lw=0.9, label="before")
    axs[1].plot(f, pl, color=OK[0], lw=1.6, label="after Low Pass at 30 Hz")
    axs[1].axvline(30, color="#666666", lw=1.0, ls=(0, (2.0, 1.4))); axs[1].text(31, pb.max() - 2, "cutoff 30 Hz", fontsize=8)
    axs[1].set_title("Low Pass: above 30 Hz, power drops by about 30 dB"); axs[1].legend(frameon=False, fontsize=8, loc="lower left")
    for a_ in axs:
        a_.set_xlabel("frequency (Hz)")
    axs[0].set_ylabel("power (dB re 1 µV²/Hz)"); save(fig, "fig-notch-lowpass")

pw = filt.compute_psd(method="welch", fmin=1, fmax=40, n_fft=int(2 * sf)); fr = pw.freqs

if want("psd"):
    d = 10 * np.log10(pw.get_data() * 1e12)
    fig, ax = plt.subplots(figsize=(6.8, 3.1))
    ax.fill_between(fr, d.mean(0) - d.std(0), d.mean(0) + d.std(0), color="black", alpha=0.12, lw=0, label="±1 SD over the 64 channels")
    ax.plot(fr, d.mean(0), color="black", lw=1.3, label="mean of the 64 channels")
    ax.axvspan(8, 13, color=OK[0], alpha=0.15, lw=0); ax.text(8.2, d.mean(0).max() + 3, "alpha 8-13 Hz", fontsize=8, color=OK[0])
    ax.set_xlabel("frequency (Hz)"); ax.set_ylabel("power (dB re 1 µV²/Hz)"); ax.legend(frameon=False, fontsize=8)
    ax.set_title("Power spectrum: power falls with frequency, with a small bump at alpha"); save(fig, "fig-psd")

if want("topo"):
    dl = pw.get_data(); alpha = dl[:, (fr >= 8) & (fr <= 13)].sum(1) / dl.sum(1) * 100
    show = ("Fz", "Cz", "Pz", "Oz", "T7", "T8")
    fig, ax = plt.subplots(figsize=(4.0, 3.4))
    im, _ = mne.viz.plot_topomap(alpha, filt.info, axes=ax, cmap="Blues", show=False, contours=0, extrapolate="head", sphere="eeglab",
                                 vlim=(0, 20))
    cb = fig.colorbar(im, ax=ax, shrink=0.7, ticks=[0, 5, 10, 15, 20]); cb.set_label("alpha 8-13 Hz\n(% of power 1-40 Hz)")
    ax.set_title("Alpha is strongest over the back of the head\n(one recording, seen from above, nose at the top;\nthe dots are the electrodes)", fontsize=9)
    save(fig, "fig-bandpower-topo")

if want("connectivity"):
    from mne_connectivity import spectral_connectivity_epochs
    picks = ["F3", "Fz", "F4", "C3", "Cz", "C4", "P3", "Pz", "P4", "O1", "Oz", "O2"]
    con = spectral_connectivity_epochs(ep.copy().pick(picks), method="wpli", fmin=8, fmax=13, faverage=True, verbose=False)
    M = con.get_data(output="dense")[:, :, 0]
    Mm = np.ma.masked_where(np.triu(np.ones_like(M, dtype=bool)), M)
    fig, ax = plt.subplots(figsize=(4.9, 4.0))
    cmap = plt.get_cmap("Blues").copy(); cmap.set_bad("#eeeeee")
    im = ax.imshow(Mm, cmap=cmap, vmin=0, vmax=1)
    ax.set_xticks(range(len(picks)), picks, fontsize=8); ax.set_yticks(range(len(picks)), picks, fontsize=8)
    for k in (2.5, 5.5, 8.5):
        ax.axhline(k, color="white", lw=1.5); ax.axvline(k, color="white", lw=1.5)
    fig.colorbar(im, ax=ax, shrink=0.8).set_label("weighted phase lag index (wPLI)\n0 = not linked, 1 = fully linked")
    ax.set_title("Alpha (8-13 Hz) links between 12 electrodes\none square per pair, one recording", fontsize=9)
    save(fig, "fig-connectivity")

if want("specparam"):
    from specparam import SpectralModel
    sm = SpectralModel(peak_width_limits=(1, 12), max_n_peaks=6, verbose=False)
    oc = filt.copy().pick(["O1", "Oz", "O2"]).compute_psd(method="welch", fmin=2, fmax=40, n_fft=int(2 * sf))
    sm.fit(oc.freqs, oc.get_data().mean(0) * 1e12)
    fm = sm.data.freqs; full = sm.results.model.modeled_spectrum; ap = sm.results.model._ap_fit; pw_ = sm.data.power_spectrum
    fig, ax = plt.subplots(figsize=(6.8, 3.4))
    ax.plot(fm, pw_, color="black", lw=0.9, label="measured spectrum (O1, Oz, O2)")
    ax.plot(fm, ap, color="#666666", lw=1.3, ls=(0, (2.0, 1.4)), label="smooth background (1/f)")
    ax.plot(fm, full, color=OK[0], lw=2.2, alpha=0.8, label="background + peaks")
    ax.fill_between(fm, ap, full, where=full > ap + 0.01, color=OK[0], alpha=0.2, lw=0, label="peaks (rhythms)")
    try:
        peaks = np.atleast_2d(sm.results.get_params("periodic"))
        for cf, _, _ in peaks:
            if 3 < cf < 38:
                yv = np.interp(cf, fm, full)
                ax.annotate(f"{cf:.0f} Hz", xy=(cf, yv), xytext=(cf, yv + 0.3), ha="center", fontsize=8,
                            arrowprops=dict(arrowstyle="-", color="#555555"))
    except Exception as e:
        print("no peak labels", e)
    ax.set_xlabel("frequency (Hz)"); ax.set_ylabel("log10 power (µV²/Hz)"); ax.legend(frameon=False, fontsize=8)
    ax.set_title("Spectral Parameterization splits the spectrum into a background and peaks"); save(fig, "fig-specparam")

if want("tfr") or want("confusion"):
    mi = mne.concatenate_raws([mne.io.read_raw_edf(f, preload=True)
                               for f in sorted(glob.glob(sys.argv[3] + "/**/S001R*.edf", recursive=True))])
    mne.datasets.eegbci.standardize(mi); mi.set_montage("standard_1005")
    evm, idm = mne.events_from_annotations(mi)

if want("tfr"):
    freqs = np.arange(6, 36, 1.0)
    epm = mne.Epochs(mi.copy().filter(1, 40), evm, {"T2": idm["T2"]}, tmin=-1.0, tmax=4.0, baseline=None, preload=True)
    tfr = epm.compute_tfr("morlet", freqs=freqs, n_cycles=freqs / 2, picks=["C3"], average=True)
    tfr.apply_baseline((-1.0, -0.2), mode="percent")
    keep = (tfr.times >= -0.8) & (tfr.times <= 3.8)
    fig, ax = plt.subplots(figsize=(7.2, 3.4))
    mm = ax.pcolormesh(tfr.times[keep], freqs, tfr.data[0][:, keep] * 100, cmap="RdBu_r", vmin=-60, vmax=60, shading="gouraud")
    ax.axvline(0, color="black", lw=1.0, ls=(0, (2.0, 1.4)))
    ax.text(0.05, 34, "imagery starts", fontsize=8)
    ax.annotate("", xy=(-0.8, 4.6), xytext=(-0.2, 4.6), arrowprops=dict(arrowstyle="-", color="black", lw=3), annotation_clip=False)
    ax.text(-0.8, 3.4, "baseline", fontsize=8)
    ax.annotate("power drop during imagery", xy=(1.6, 12), xytext=(1.0, 25.5), fontsize=8, arrowprops=dict(arrowstyle="->", color="black"), bbox=dict(boxstyle="round,pad=0.2", fc="white", ec="none", alpha=0.85))
    ax.annotate("short response to the cue", xy=(0.15, 20), xytext=(0.5, 31), fontsize=8, arrowprops=dict(arrowstyle="->", color="black"), bbox=dict(boxstyle="round,pad=0.2", fc="white", ec="none", alpha=0.85))
    for lo, hi, nm in [(8, 13, "alpha / mu"), (13, 30, "beta")]:
        ax.annotate("", xy=(3.95, lo), xytext=(3.95, hi), arrowprops=dict(arrowstyle="-", color="black"), annotation_clip=False)
        ax.text(4.0, (lo + hi) / 2, nm, fontsize=8, va="center")
    fig.colorbar(mm, ax=ax, pad=0.16).set_label("power change from the baseline (%)\nblue = less, red = more")
    ax.set_xlabel("time from the start of imagery (s)"); ax.set_ylabel("frequency (Hz)")
    ax.set_title(f"Imagined right fist ({len(epm)} trials): 8-17 Hz power drops over the left motor area (C3)", fontsize=9)
    save(fig, "fig-tfr")

if want("confusion"):
    from mne.decoding import CSP
    from sklearn.discriminant_analysis import LinearDiscriminantAnalysis as LDA
    from sklearn.pipeline import make_pipeline
    from sklearn.model_selection import cross_val_predict, StratifiedKFold
    from sklearn.metrics import confusion_matrix
    e2 = mne.Epochs(mi.copy().filter(7, 30), evm, {"T1": idm["T1"], "T2": idm["T2"]}, tmin=0.5, tmax=2.5, baseline=None, preload=True)
    X = e2.get_data(picks="eeg"); y = e2.events[:, 2]
    pred = cross_val_predict(make_pipeline(CSP(n_components=4, log=True), LDA()), X, y,
                             cv=StratifiedKFold(5, shuffle=True, random_state=42))
    cm = confusion_matrix(y, pred)
    fig, ax = plt.subplots(figsize=(4.0, 3.6))
    ax.imshow(cm, cmap="Blues", vmin=0)
    for i in range(2):
        for j in range(2):
            ax.text(j, i, f"{cm[i, j]} trials\n({cm[i, j] / cm[i].sum() * 100:.0f}% of row)", ha="center", va="center",
                    fontsize=10, color="white" if cm[i, j] > cm.max() / 2 else "black")
    ax.set_xticks([0, 1], ["left", "right"]); ax.set_yticks([0, 1], ["left", "right"])
    ax.set_xlabel("what the model said"); ax.set_ylabel("true class (imagined fist)")
    ax.set_title(f"{int((pred == y).sum())} of {len(y)} trials correct ({(pred == y).mean() * 100:.0f}%), chance = 50%", fontsize=9)
    save(fig, "fig-confusion")
