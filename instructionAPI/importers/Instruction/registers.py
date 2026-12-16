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
An architecture-agnostic representation of a machine register.
"""

from dataclasses import dataclass


@dataclass
class Register:
    """
    A machine register with name, alias, id, and category
    """

    name: str
    alias: str
    id: int
    category: str

    def __lt__(self, other):
        return (
            self.category < other.category
            or (self.category == other.category and self.id < other.id)
            or (self.id == other.id and self.name < other.name)
            or (self.name == other.name and self.category < other.category)
        )

    def __hash__(self):
        return hash((self.name, self.alias, self.id, self.category))

    def __format__(self, fmt: str) -> str:
        return (
            f"({self.name}, alias='{self.alias}', id={self.id}, cat='{self.category}')"
        )

    # A register is uniquely identified by its category and ID
    def __eq__(self, rhs):
        return self.id == rhs.id and self.category == rhs.category


class RegisterParser(object):
    def __init__(self):
        self.external_: list[Register] = []
        self.dyninst_: list[Register] = []
        self.sysregs_: list[Register] = []

    @property
    def sysregs(self) -> list[Register]:
        return self.sysregs_

    @property
    def dyninst(self) -> list[Register]:
        return self.dyninst_

    @property
    def external(self) -> list[Register]:
        return self.external_

    def dump_xlat_tables(self, file: str) -> None: ...
