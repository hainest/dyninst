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
Helper functions for reading Dyninst registers.
"""

from Instruction.registers import Register

import re


def load(src_dir: str, arch: str) -> list[Register]:
    """
    Parse Dyninst registers in `src_dir` for `arch`

    Parameters:
        src_dir (str): Directory containing Dyninst source tree
        arch (str): The architecture name

    Returns:
        A list of registers
    """

    arch = arch.lower()

    # DEF_REGISTER(<NAME>, <ID> | <CATEGORY> | Arch_<ARCH>)
    reg_pattern = re.compile(r"DEF_REGISTER\((.+)?,(\d+)\|(.+)?\|")

    # DEF_REGISTER_ALIAS(<ALIAS>, <REAL>)
    alias_pattern = re.compile(r"DEF_REGISTER_ALIAS\((.+)?,(.+)?\)")

    registers: list[Mnemonic] = []

    src_file = f"{src_dir}/common/h/registers/{arch}_regs.def"

    with open(src_file, "r", encoding="utf-8") as f:
        for line in f:
            line = re.sub(r"\s", "", line)

            if not line.startswith("DEF_REGISTER"):
                continue

            matches = reg_pattern.search(line)
            if matches is not None:
                if len(matches.groups()) != 3:
                    raise RuntimeError(f"Failed to find match for '{line}'")
                name, id, category, alias = *matches.groups(), ""
            else:
                matches = alias_pattern.search(line)

                if matches is None or len(matches.groups()) != 2:
                    raise RuntimeError(f"Failed to find match for '{line}'")

                name, alias, id, category = *matches.groups(), 0, ""

            registers.append(Register(name, alias, id, category))

    return sorted(registers)
