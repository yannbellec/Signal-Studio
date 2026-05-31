"""Shared matplotlib plot configuration for Signal Studio."""
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402

PLOT_DPI = 200
FIGURE_WIDTH = 8.0
FIGURE_HEIGHT = 6.0
FIGURE_SMALL_HEIGHT = 4.5

FONT_TITLE = 16
FONT_LABEL = 13
FONT_TICK = 11
FONT_ANNOTATION = 10
FONT_LEGEND = 11

DARK_BG = "#141418"
DARK_TEXT = "#e8e8ec"
DARK_LABEL = "#c0c0c8"
DARK_GRID = "#404048"
DARK_SPINE = "#505058"

LIGHT_BG = "white"


def apply_dark_style():
    plt.rcParams.update({
        "figure.facecolor": DARK_BG,
        "axes.facecolor": DARK_BG,
        "text.color": DARK_TEXT,
        "axes.labelcolor": DARK_LABEL,
        "xtick.color": DARK_LABEL,
        "ytick.color": DARK_LABEL,
        "axes.edgecolor": DARK_SPINE,
        "grid.color": DARK_GRID,
        "font.size": FONT_TICK,
        "axes.titlesize": FONT_TITLE,
        "axes.labelsize": FONT_LABEL,
        "xtick.labelsize": FONT_TICK,
        "ytick.labelsize": FONT_TICK,
        "legend.fontsize": FONT_LEGEND,
        "figure.dpi": PLOT_DPI,
        "savefig.dpi": PLOT_DPI,
    })


def apply_light_style():
    plt.rcParams.update({
        "figure.facecolor": LIGHT_BG,
        "axes.facecolor": LIGHT_BG,
        "font.size": FONT_TICK,
        "axes.titlesize": FONT_TITLE,
        "axes.labelsize": FONT_LABEL,
        "xtick.labelsize": FONT_TICK,
        "ytick.labelsize": FONT_TICK,
        "legend.fontsize": FONT_LEGEND,
        "figure.dpi": PLOT_DPI,
        "savefig.dpi": PLOT_DPI,
    })
