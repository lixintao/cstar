"""Check cstar_magic.py: python test_cstar_magic.py"""
import cstar_magic as c

r = c.run('int a[41]; int i;\nint main() {\n forall i = 1 to 40 do { a[i] = i * i; }\n'
          ' cout << "a[40] = " << a[40] << endl;\n return 0;\n}')
assert r.ok and r.output == "a[40] = 1600" and r.par_time < r.seq_time and r.processors > 1, r.raw
r = c.run("int main() { int x; x = ; return 0; }")
assert not r.ok and "Expression Error" in r.error and "compilation" in repr(r), r.raw
r = c.run('int a[5]; int main() { int i; i = 9; cout << "before" << endl; a[i] = 1; return 0; }')
assert not r.ok and r.output == "before" and "INVALID INDEX" in r.error and r.seq_time, r.raw
r = c.run('int main() { int x; int y; cin >> x >> y; cout << "sum " << x + y << endl; return 0; }', input="3 4")
assert r.ok and r.output.split() == ["sum", "7"], r.raw
r = c.run("int main() { int i; i = 1; while (i > 0) { i = 1; } return 0; }", timeout=3)
assert not r.ok and "more than 3 seconds" in r.error, r
print("all 5 checks passed")
