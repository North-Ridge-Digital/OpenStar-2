"""List record keys per data type in the record index pickle (read-only).

usage: python record_keys_probe.py <record_index.pkl> <dataType> [<dataType> ...]
"""
import pickle
import sys

idx = pickle.load(open(sys.argv[1], "rb"))["idx"]
for dt in sys.argv[2:]:
    keys = sorted(k for (t, k) in idx if t == dt)
    print(f"{dt}: {len(keys)}")
    for k in keys[:12]:
        print("   ", k)
