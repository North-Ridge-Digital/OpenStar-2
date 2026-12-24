"""Count which saved record bodies of given types carry a member (reads the record index pickle only).

usage: python record_member_probe.py <record_index.pkl> <member> <dataType> [<dataType> ...]
"""
import pickle
import sys

idx = pickle.load(open(sys.argv[1], "rb"))["idx"]
member = sys.argv[2]
for dt in sys.argv[3:]:
    bodies = [(k, b) for (t, k), b in idx.items() if t == dt]
    withm = [(k, b) for k, b in bodies if f"<{member}" in b]
    print(f"{dt}: {len(bodies)} records, {len(withm)} carry <{member}>")
    for k, b in (withm or bodies)[:2]:
        i = b.find(f"<{member}")
        print("   ", k, "|", (b[i:i + 120] if i >= 0 else b[:120]).replace("\n", " "))
