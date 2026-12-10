# Графики по results.csv (запускать после bench.exe):
#     python plot_results.py
# Нужен matplotlib:  pip install matplotlib
# Получатся build.png, search.png, histogram.png.
import csv
from collections import defaultdict
import matplotlib.pyplot as plt

# Цвет и маркер закреплены за структурой и одинаковы на всех графиках.
STYLE = {
    "hash":           ("#2a78d6", "o", "Хеш-таблица"),
    "bst":            ("#eb6834", "s", "Обычное дерево (BST)"),
    "avl":            ("#1baf7a", "^", "AVL-дерево"),
    "sorted_seq":     ("#eda100", "D", "SortedSequence (сортировка + массив)"),
    "binary_1:1":     ("#eda100", "D", "Бинпоиск 1:1"),
    "golden_618:382": ("#e87ba4", "v", "Бинпоиск, золотое сечение"),
    "split_1:3":      ("#008300", "P", "Бинпоиск 1:3"),
}
ORDERS = [("ascending", "по возрастанию"), ("descending", "по убыванию"), ("random", "вперемешку")]
TITLES = {
    "build":     "Построение структуры (время на один элемент)",
    "search":    "Поиск всех ключей (время на один поиск)",
    "histogram": "Построение гистограммы по возрасту (время на одного человека)",
}

data = defaultdict(list)   # (experiment, structure, order) -> [(n, ns_per_op)]
with open("results.csv", encoding="utf-8") as f:
    for row in csv.DictReader(f):
        key = (row["experiment"], row["structure"], row["order"])
        data[key].append((int(row["n"]), float(row["ns_per_op"])))

for experiment, title in TITLES.items():
    fig, axes = plt.subplots(1, 3, figsize=(16, 5), sharey=True)
    for ax, (order, orderTitle) in zip(axes, ORDERS):
        for structure, (color, marker, label) in STYLE.items():
            points = sorted(data.get((experiment, structure, order), []))
            if not points:
                continue
            ns = [p[0] for p in points]
            ys = [p[1] for p in points]
            ax.plot(ns, ys, color=color, marker=marker, markersize=8, linewidth=2, label=label)
        ax.set_xscale("log")
        ax.set_yscale("log")
        ax.set_title("Вход " + orderTitle)
        ax.set_xlabel("N, элементов")
        ax.grid(True, which="major", color="#e4e3dd", linewidth=0.8)
        for side in ("top", "right"):
            ax.spines[side].set_visible(False)
    axes[0].set_ylabel("нс на операцию (лог. шкала)")
    handles, labels = axes[2].get_legend_handles_labels()
    fig.legend(handles, labels, loc="lower center", ncol=len(labels), frameon=False)
    fig.suptitle(title)
    fig.tight_layout(rect=(0, 0.08, 1, 1))
    fig.savefig(experiment + ".png", dpi=120)
    print("saved", experiment + ".png")
