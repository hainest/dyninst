# See the dyninst/COPYRIGHT file for copyright information.
#
# We provide the Paradyn Tools (below described as "Paradyn")
# on an AS IS basis, and do not warrant its validity or performance.
# We reserve the right to update, modify, or discontinue this
# software at any time.  We shall have no obligation to supply such
# updates or modifications or any other form of support to you.
#
# By your use of Paradyn, you understand and agree that we (or any
# other person or entity with proprietary rights in Paradyn) are
# under no obligation to provide either maintenance services,
# update services, notices of latent defects, or correction of
# defects for Paradyn.
#
# This library is free software; you can redistribute it and/or
# modify it under the terms of the GNU Lesser General Public
# License as published by the Free Software Foundation; either
# version 2.1 of the License, or (at your option) any later version.
#
# This library is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
# Lesser General Public License for more details.
#
# You should have received a copy of the GNU Lesser General Public
# License along with this library; if not, write to the Free Software
# Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA

"""
Helper function for reading Dyninst registers.
"""

import dyninst.MachRegister as MachRegister
import re


def load(src_dir: str, arch: str) -> list[MachRegister]:
    """
    Parse all registers from Dyninst for `arch`

    Parameters:
        src_dir (str): Dyninst source directory
        arch (str): The architecture (e.g., x86_64)

    Returns:
        A list of the MachRegisters for `arch`.
    """

    regs: list[MachRegister] = []

    file = src_dir + f"/common/h/registers/{arch}_regs.def"
    with open(file, "r", encoding="utf-8") as f:
        for line in f:
            line = re.sub(r"\s+", "", line).lower()

            if not line.startswith("def_register"):
                continue

            if line.startswith("def_register_alias("):
                # Format is DEF_REGISTER_ALIAS(X, Y)
                istart = line.index("def_register_alias(") + 19
                iend = line.index(")")
                (name, alias) = line[istart:iend].split(",")
                regs.append(MachRegister.from_alias(name, alias, arch))
            else:
                # Format is DEF_REGISTER(<name>, <id> | <alias> | <category> | Arch_<ARCH>)
                istart = line.index("def_register(") + 13
                iend = line.index(")")
                args = line[istart:iend].split("|")
                regs.append(MachRegister.from_definition(*args, arch=arch))

    print(f"Found {len(regs)} Dyninst registers")

    return regs
