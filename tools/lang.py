# lang/*.txt (wiersz w wiersz do en.txt) -> src/lang.inc. Sprawdza, czy każdy tekst z kodu ma tłumaczenie.
import re, os
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
L = "de fr es it pt nl cs sk uk ru tr zh".split()
read = lambda n: open(f"{root}/lang/{n}.txt", encoding="utf-8").read().rstrip("\n").split("\n")
en = read("en"); T = {l: read(l) for l in L}
for l in L: assert len(T[l]) == len(en), (l, len(T[l]), len(en))
used = {}
for f in os.listdir(root + "/src"):
    if f.endswith(".cpp"):
        for m in re.finditer(r'TR\("(?:[^"\\]|\\.)*", "((?:[^"\\]|\\.)*)"\)', open(f"{root}/src/{f}", encoding="utf-8").read()): used[m.group(1)] = 1
used.update({d: 1 for d in "Monday Tuesday Wednesday Thursday Friday Saturday Sunday".split()})
missing = [k for k in used if k.strip() not in en]; assert not missing, missing
rows = []
for k in sorted(used):
    i = en.index(k.strip()); a, b = k[:len(k) - len(k.lstrip())], k[len(k.rstrip()):]
    for l in L: assert T[l][i].strip() and '"' not in T[l][i] and T[l][i].count("\\n") == k.count("\\n"), (l, k)
    rows.append('{L"%s", {%s}},' % (k, ", ".join('L"%s%s%s"' % (a, T[l][i].strip(), b) for l in L)))
open(root + "/src/lang.inc", "w", encoding="utf-8").write("// Plik z tools/lang.py\n" + "\n".join(rows) + "\n")
print(len(rows), "tekstów,", len(L) + 2, "języków")
