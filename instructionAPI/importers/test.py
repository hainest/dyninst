from capstone.aarch64 import mnemonics as capm

cap_dir = "/home/tim/workspace/capstone-engine/capstone/build/install"
dyn_dir = "/home/tim/paradyn/dyninst"

ms = capm.load(cap_dir, dyn_dir)

for a in ms.aliases:
    print(a)
