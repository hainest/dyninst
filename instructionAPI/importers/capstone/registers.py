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
Helper functions for reading Capstone registers.
"""

import re

from Instruction.registers import Register


def load(src_dir: str, arch: str) -> list[Register]:
    """
    Parse normal registers from Capstone installation in `src_dir` for `arch`

    Parameters:
        src_dir (str): Directory containing Capstone arch file
        arch (str): The architecture prefix (`arch`_INS)

    Returns:
        A list of registers
    """

    # Format: <ARCH>_REG_<NAME> = NUMBER
    return _parse(src_dir, arch, "REG")


def load_sysregs(src_dir: str, arch: str) -> list[Register]:
    """
    Parse system registers from Capstone installation in `src_dir` for `arch`

    Parameters:
        src_dir (str): Directory containing Capstone arch file
        arch (str): The architecture prefix (`arch`_INS)

    Returns:
        A list of registers
    """

    # Format: <ARCH>_SYSREG_<NAME> = NUMBER,
    return _parse(src_dir, arch, "SYSREG")


def _parse(src_dir: str, arch: str, category: str) -> list[Register]:
    arch = arch.upper()

    src_file = f"{src_dir}/include/capstone/{arch.lower()}.h"

    with open(src_file, "r", encoding="utf-8") as fd:
        registers: list[str] = []

        prefix = f"{arch}_{category}"

        pattern = re.compile(rf"{prefix}_(\w)?")

        for line in fd:
            line = re.sub(r"\s", "", line)

            if not line.startswith(prefix):
                continue

            matches = pattern.search(line)

            if not matches or len(matches.groups()) != 1:
                raise RuntimeError(f"Failed to find match for '{line}'")

            registers.append(Register(matches[1].lower(), "", 0, ""))

    return registers
