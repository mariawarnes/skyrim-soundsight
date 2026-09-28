"""Offline audit of the exact Skyrim executable targeted by the 0.2.0 update.

Dependencies: pefile, capstone. Reads the executable without loading or modifying it.
Usage: python Inspect-Runtime.py 'D:/SteamLibrary/steamapps/common/Skyrim Special Edition/SkyrimSE.exe'
"""
import hashlib
import json
from pathlib import Path
import struct
import sys

import capstone
import pefile

path = Path(sys.argv[1])
data = path.read_bytes()
digest = hashlib.sha256(data).hexdigest()
expected = "846efccf0c1374d71f892907f46549560f2fcb0a75cb87a3eed438baa0f1402f"
if digest != expected:
    sys.exit("Executable differs from the audited 1.7.104 build; manual inspection required.")
pe = pefile.PE(data=data)
base = pe.OPTIONAL_HEADER.ImageBase
checks = {}
checks["x3daudio_import"] = any(
    entry.dll.lower() == b"x3daudio1_7.dll" and
    any(item.name == b"X3DAudioCalculate" and item.address - base == 0x17C8C28 for item in entry.imports)
    for entry in pe.DIRECTORY_ENTRY_IMPORT
)
table = struct.unpack("<25Q", pe.get_data(0x1A21110, 25 * 8))
checks["spatial_update_slot"] = table[0x0D] == base + 0xCD9B60
checks["sound_update_slot"] = table[0x0E] == base + 0xCDA120
checks["sound_update_entry"] = pe.get_data(0xCDA120, 15) == bytes.fromhex("48 89 5c 24 08 48 89 74 24 10 57 48 83 ec 40")
decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
instructions = list(decoder.disasm(pe.get_data(0xCD9B60, 0x5C0), base + 0xCD9B60))
checks["emitter_identity"] = any(i.mnemonic == "lea" and i.op_str == "r8, [rsi + 0x168]" for i in instructions)
checks["dsp_offset"] = any(i.mnemonic == "lea" and i.op_str == "rbx, [rsi + 0x130]" for i in instructions)
call = next((i for i in instructions if i.address == base + 0xCD9E21), None)
checks["spatial_import_call"] = call is not None and call.mnemonic == "call" and call.op_str == "qword ptr [rip + 0xaeee01]"
report = {"version": "1.7.104.0", "sha256": digest, "checks": checks, "passed": all(checks.values())}
print(json.dumps(report, indent=2))
sys.exit(0 if report["passed"] else 1)
