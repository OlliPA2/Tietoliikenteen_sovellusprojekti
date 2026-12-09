"""Piirtää posterin kuvat 1 ja 3 projektin omasta mittausdatasta.

Ajo: python tee_kuvat.py   (posteri-kansiosta)
Lukee ../koodit/kiihtyvyysdata_mysql.csv ja ../koodit/keskipisteet.h
"""
import re
from pathlib import Path

import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

HERE = Path(__file__).parent
KOODIT = HERE.parent / "koodit"
OUT = HERE / "kuvat"
OUT.mkdir(exist_ok=True)

plt.rcParams.update({"font.family": "Arial", "font.size": 8})

TEAL = "#49B7CD"
INK = "#1F2D3A"
VARIT = ["#2a78b5", "#e0782a", "#3a9a5b", "#c4413f", "#8a63b8", "#49B7CD"]

data = np.loadtxt(KOODIT / "kiihtyvyysdata_mysql.csv", delimiter=",",
                  skiprows=1, encoding="utf-8-sig")
xyz, suunta = data[:, :3], data[:, 3].astype(int)

h = (KOODIT / "keskipisteet.h").read_text(encoding="utf-8")
cp = np.array([[float(v) for v in re.findall(r"([\d.]+)f", rivi)]
               for rivi in re.findall(r"\{([^{}]*f[^{}]*)\}", h)])
assert cp.shape == (6, 3), cp.shape

# ---------- Kuva 1: mitattu data 3D + K-means-keskipisteet ----------
fig = plt.figure(figsize=(3.3, 3.2), dpi=300)
ax = fig.add_subplot(111, projection="3d")
for s in range(1, 7):
    m = xyz[suunta == s]
    ax.scatter(m[:, 0], m[:, 1], m[:, 2], s=6, color=VARIT[s - 1],
               alpha=0.8, depthshade=False, label=f"Asento {s}")
ax.scatter(cp[:, 0], cp[:, 1], cp[:, 2], s=70, marker="x", color=INK,
           linewidths=1.6, depthshade=False, label="K-means-keskipiste")
for a, n in ((ax.set_xlabel, "X"), (ax.set_ylabel, "Y"), (ax.set_zlabel, "Z")):
    a(n, labelpad=-2)
for lim in (ax.set_xlim, ax.set_ylim, ax.set_zlim):
    lim(1100, 1900)
ticks = [1200, 1500, 1800]
ax.set_xticks(ticks); ax.set_yticks(ticks); ax.set_zticks(ticks)
ax.tick_params(labelsize=6, pad=-2)
ax.set_box_aspect((1, 1, 1))
ax.view_init(elev=22, azim=-55)
for pane in (ax.xaxis.pane, ax.yaxis.pane, ax.zaxis.pane):
    pane.set_facecolor("#f4f8fa")
fig.legend(*ax.get_legend_handles_labels(), loc="lower center", ncol=4,
           fontsize=6.5, frameon=False, handletextpad=0.2, columnspacing=0.8,
           markerscale=1.3)
fig.subplots_adjust(left=0.0, right=0.95, bottom=0.12, top=1.02)
fig.savefig(OUT / "kuva1_mittausdata.png", dpi=300, bbox_inches="tight", pad_inches=0.03)
plt.close(fig)

# ---------- Kuva 3: confusion matrix (lähin keskipiste) ----------
et = np.linalg.norm(xyz[:, None, :] - cp[None, :, :], axis=2)
ennuste = et.argmin(axis=1)            # keskipisteen indeksi 0..5
cm = np.zeros((6, 6), int)
for oikea, enn in zip(suunta - 1, ennuste):
    cm[oikea, enn] += 1
oikein = np.trace(cm)
print("Confusion matrix:\n", cm, f"\nOikein {oikein}/{cm.sum()}")

fig, ax = plt.subplots(figsize=(3.2, 2.75), dpi=300)
from matplotlib.colors import LinearSegmentedColormap
cmap = LinearSegmentedColormap.from_list("oamk", ["#ffffff", TEAL, "#1d6f82"])
ax.imshow(cm, cmap=cmap, vmin=0, vmax=100)
for i in range(6):
    for j in range(6):
        v = cm[i, j]
        ax.text(j, i, str(v), ha="center", va="center", fontsize=8,
                fontweight="bold" if v else "normal",
                color="white" if v > 60 else ("#9aa7b1" if v == 0 else INK))
lab = [str(i) for i in range(1, 7)]
ax.set_xticks(range(6), lab); ax.set_yticks(range(6), lab)
ax.set_xlabel("Tunnistettu asento (lähin keskipiste)")
ax.set_ylabel("Todellinen asento")
ax.set_xticks(np.arange(-.5, 6), minor=True); ax.set_yticks(np.arange(-.5, 6), minor=True)
ax.grid(which="minor", color="#d5dde3", linewidth=0.6)
ax.tick_params(which="minor", length=0)
ax.tick_params(length=0)
for s in ax.spines.values():
    s.set_color("#d5dde3")
ax.set_title(f"Oikein {oikein}/{cm.sum()} ({100*oikein/cm.sum():.0f} %)",
             fontsize=8.5, color=INK, fontweight="bold")
fig.tight_layout(pad=0.3)
fig.savefig(OUT / "kuva3_confusion_matrix.png", dpi=300)
plt.close(fig)
