#!/usr/bin/env python3
# Compare the C core against the ORIGINAL decode() from AMITSEDecrypt.py,
# byte-for-byte, over many random 40-byte hashes.
import os, subprocess, sys

# --- original decode(), copied verbatim from the user's script ---
def decode(pw_hash):
    dec = pw_hash ^ 0x5B93B62611BA6C4DC7E022747D07D89A332E8EC1E95444E89F7BFA0E55A2B0350BC9665CC1EF1C83
    res = hex(dec)[2:]
    fin = ""
    i = 0
    for char in res:
        if i % 4 < 2:
            fin += char
        i += 1
    return bytes.fromhex(fin).decode(errors="ignore")
# -----------------------------------------------------------------

N = 20000

lines = []
hashes = []
for _ in range(N):
    b = os.urandom(40)
    hashes.append(b)
    lines.append(b.hex())

# Add some hand-picked edge cases (ASCII-like passwords, leading zeros, etc.)
edge = [
    bytes(40),                                   # all zero
    bytes([0]*39 + [1]),                         # tiny value
    bytes([0x5B] + [0]*39),                      # dec top byte becomes 0
    bytes([0x5A] + [0]*39),                      # dec top nibble 0x01
    bytes.fromhex("5b93b62611ba6c4dc7e022747d07d89a332e8ec1"  # dec = all zero-ish
                  "e95444e89f7bfa0e55a2b0350bc9665cc1ef1c83"),
]
for e in edge:
    hashes.append(e); lines.append(e.hex())

stdin_data = ("\n".join(lines) + "\n").encode()
out = subprocess.run(["./amipass_cli", "--decode-hex"], input=stdin_data,
                     capture_output=True).stdout.decode().splitlines()

# C skips malformed lines; every line here is exactly 80 hex chars, so counts match.
assert len(out) == len(hashes), f"line count mismatch: C={len(out)} py={len(hashes)}"

mismatches = 0
py_errors = 0
checked = 0
for b, cline in zip(hashes, out):
    pw_hash = int.from_bytes(b, "big")
    try:
        py = decode(pw_hash).encode("utf-8").hex()
    except ValueError:
        py_errors += 1
        continue  # Python crashes on odd-length hex; C degrades gracefully instead
    checked += 1
    if py != cline:
        mismatches += 1
        if mismatches <= 5:
            print("MISMATCH hash=", b.hex())
            print("  py:", py)
            print("  c :", cline)

print(f"\nTotal inputs     : {len(hashes)}")
print(f"Python ValueError: {py_errors}  (odd-length hex; C handles these without crashing)")
print(f"Compared         : {checked}")
print(f"Mismatches       : {mismatches}")
sys.exit(1 if mismatches else 0)
