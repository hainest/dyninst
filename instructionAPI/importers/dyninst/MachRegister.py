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
Dyninst MachRegister
"""

from dataclasses import dataclass


@dataclass
class MachRegister:
    """
    A Dyninst MachRegister

    Attributes:
        name (str): Register name
        id (str): Base IDs for aliased regs (e.g., BASEA for eax/rax)
        alias (str): Register length (FULL, L_REG, etc.)
        category (str): Register category (GPR, SPR, etc.)
        name_alias (str): Third-party name alias
    """

    name: str
    id: str
    alias: str
    category: str
    arch: str
    name_alias: str


def from_alias(base_name: str, alias_name: str, arch: str) -> MachRegister:
    """
    Create a MachRegister from a DEF_REGISTER_ALIAS declaration
    """
    return MachRegister(base_name, "", "", "", arch, alias_name)


def from_definition(*args, arch: str) -> MachRegister:
    """
    Create a MachRegister from a DEF_REGISTER declaration
    """
    if len(args) == 3:
        return MachRegister(*args, "", arch, "")

    return MachRegister(*args, arch, "")
