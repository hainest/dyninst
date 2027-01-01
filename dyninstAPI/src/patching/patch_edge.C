/*
 * See the dyninst/COPYRIGHT file for copyright information.
 *
 * We provide the Paradyn Tools (below described as "Paradyn")
 * on an AS IS basis, and do not warrant its validity or performance.
 * We reserve the right to update, modify, or discontinue this
 * software at any time.  We shall have no obligation to supply such
 * updates or modifications or any other form of support to you.
 *
 * By your use of Paradyn, you understand and agree that we (or any
 * other person or entity with proprietary rights in Paradyn) are
 * under no obligation to provide either maintenance services,
 * update services, notices of latent defects, or correction of
 * defects for Paradyn.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

#include "mapped_object.h"
#include "patching/patch_block.h"
#include "patching/patch_edge.h"

namespace Dyninst { namespace DyninstAPI {

  patch_edge::patch_edge(ParseAPI::Edge *e, patch_block *s, patch_block *t)
      : PatchEdge(e, s, t) {
  }

  // For forked process
  patch_edge::patch_edge(const patch_edge *parent, mapped_object *child)
      : PatchEdge(parent, parent->src_ ? child->findBlock(parent->src()->llb()) : nullptr,
                  parent->trg_ ? child->findBlock(parent->trg()->llb()) : nullptr) {
  }

  AddressSpace *patch_edge::proc() {
    return src()->proc();
  }

  patch_block *patch_edge::src() const {
    return SCAST_BI(src_);
  }

  patch_block *patch_edge::trg() const {
    return SCAST_BI(trg_);
  }

}}
