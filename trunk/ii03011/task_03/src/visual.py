"""Показ результатов симуляции: график, таблица (прокрутка колесом мыши), показатели.
Использование: python visual.py results/last.csv
Окно открывается автоматически, копия графика сохраняется в doc/img.
"""
import csv
import os
import sys

import matplotlib.pyplot as plt

BASE_DIR = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PLANTS = {"1": "Линейная 1.1", "2": "Нелинейная 2.5", "3": "Интегратор 3.9"}


def read_csv(path):
    """Читает CSV: строка '#...' - параметры запуска, далее k,t,w,y,u,e."""
    meta, data = {}, []
    with open(path, "r", encoding="utf-8-sig", newline="") as f:
        for line in f:
            if not line.strip():
                continue
            if line.startswith("#"):
                for part in line[1:].strip().split(","):
                    if "=" in part:
                        k, v = part.split("=", 1)
                        meta[k.strip()] = v.strip()
            else:
                data.append(line)
    rows = list(csv.DictReader(data))
    cols = {k: [float(r[k]) for r in rows] for k in ("k", "t", "w", "y", "u", "e")}
    return meta, cols


def metrics(cols):
    """Статическая ошибка, перерегулирование, время установления (по зоне 2 %)."""
    w, y, t, e = cols["w"][-1], cols["y"], cols["t"], cols["e"]
    start = y[0]
    step = w - start
    overshoot = 0.0
    if step != 0:
        extreme = max(y) if step > 0 else min(y)
        overshoot = max(0.0, (extreme - w) / abs(step) * 100.0)
    band = 0.02 * abs(step) if step != 0 else 0.02
    settle = None
    for i in range(len(y)):
        if all(abs(v) <= band for v in e[i:]):
            settle = t[i]
            break
    return {
        "final": y[-1],
        "static_error": e[-1],
        "overshoot": overshoot,
        "settle": settle,
    }


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(BASE_DIR, "results", "last.csv")
    if not os.path.exists(path):
        print("ОШИБКА: файл не найден:", path)
        return 1

    meta, cols = read_csv(path)
    m = metrics(cols)
    total = len(cols["k"])

    plant = PLANTS.get(meta.get("plant", ""), "?")
    title = (f"{plant}, режим {meta.get('mode', '?')}: w={meta.get('sp')}, "
             f"Kp={meta.get('kp')}, Ki={meta.get('ki')}, Kd={meta.get('kd')}, dt={meta.get('dt')}")
    settle_txt = "не достигнуто" if m["settle"] is None else f"{m['settle']:.4g}"
    stats = (f"y_кон = {m['final']:.4f}   статическая ошибка = {m['static_error']:.4f}   "
             f"перерегулирование = {m['overshoot']:.2f} %   время установления (2 %) = {settle_txt}")
    converged = meta.get("conv") == "1"
    verdict = "ДА" if converged else "НЕТ"
    stats += f"   сходимость к w (|e| <= {meta.get('eps')}): {verdict}"
    print(title)
    print(stats)

    fig = plt.figure(figsize=(14, 8))
    fig.suptitle(title, fontsize=13, fontweight="bold")
    fig.text(0.5, 0.925, stats, ha="center", fontsize=10)

    ax_y = fig.add_axes([0.06, 0.55, 0.50, 0.33])
    ax_u = fig.add_axes([0.06, 0.09, 0.50, 0.33], sharex=ax_y)
    ax_t = fig.add_axes([0.60, 0.09, 0.38, 0.79])
    ax_t.axis("off")

    ax_y.plot(cols["t"], cols["y"], color="tab:blue", label="y(t)")
    ax_y.plot(cols["t"], cols["w"], "--", color="tab:green", label="w (уставка)")
    ax_y.set_title("Выходная величина")
    ax_y.set_ylabel("y")
    ax_y.grid(True)
    ax_y.legend()

    ax_u.plot(cols["t"], cols["u"], color="tab:red")
    ax_u.set_title("Управляющее воздействие")
    ax_u.set_xlabel("t")
    ax_u.set_ylabel("u")
    ax_u.grid(True)

    # копия графика для отчёта (до показа окна)
    img_dir = os.path.join(BASE_DIR, "doc", "img")
    os.makedirs(img_dir, exist_ok=True)
    name = (f"plant{meta.get('plant')}_{meta.get('mode')}_sp{meta.get('sp')}"
            f"_kp{meta.get('kp')}_ki{meta.get('ki')}_kd{meta.get('kd')}.png")
    fig.savefig(os.path.join(img_dir, name), dpi=130)
    print("Копия графика:", os.path.join("doc", "img", name))

    # таблица с прокруткой
    rows_visible = 22
    state = {"first": 0}

    def update_table():
        ax_t.clear()
        ax_t.axis("off")
        a = state["first"]
        b = min(a + rows_visible, total)
        cells = [["k", "t", "w", "y", "u", "e"]]
        for i in range(a, b):
            cells.append([str(int(cols["k"][i])), f"{cols['t'][i]:.3f}",
                          f"{cols['w'][i]:.3f}", f"{cols['y'][i]:.4f}",
                          f"{cols['u'][i]:.4f}", f"{cols['e'][i]:.4f}"])
        table = ax_t.table(cellText=cells, loc="upper center", cellLoc="center")
        table.auto_set_font_size(False)
        table.set_fontsize(9)
        table.scale(1, 1.3)
        for col in range(6):
            table[(0, col)].set_text_props(fontweight="bold")
        ax_t.set_title(f"Строки {a}-{b - 1} из {total} (колесо мыши - прокрутка)", fontsize=9)

    def on_scroll(event):
        step = 3 if event.button == "down" else -3
        state["first"] = max(0, min(state["first"] + step, max(0, total - rows_visible)))
        update_table()
        fig.canvas.draw_idle()

    update_table()
    fig.canvas.mpl_connect("scroll_event", on_scroll)
    plt.show()
    return 0


if __name__ == "__main__":
    sys.exit(main())