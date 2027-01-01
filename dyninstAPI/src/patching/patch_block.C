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

#include "debug.h"
#include "parsing/parse_block.h"
#include "patching/function.h"
#include "patching/patch_edge.h"
#include "PatchModifier.h"

namespace Dyninst { namespace DyninstAPI {

  patch_block::patch_block(ParseAPI::Block *ib, mapped_object *obj)
      : PatchBlock(ib, obj) {
    // We create edges lazily
  }

  // Fork constructor
  patch_block::patch_block(const patch_block *parent, mapped_object *childObj)
      : PatchBlock(parent, childObj), _ignorePowerPreamble(parent->_ignorePowerPreamble) {
    // We also need to copy edges.
    // Thing is, those blocks may not exist yet...
    // So we wait, and do edges after all blocks have
    // been created
  }

  AddressSpace *patch_block::addrSpace() const {
    return obj()->proc();
  }

  patch_edge *patch_block::getFallthrough() {
    for (PatchAPI::PatchEdge *t : targets()) {
      if (t->isFallthrough() || t->isCallFallthrough()) {
        return SCAST_EI(t);
      }
    }
    return nullptr;
  }

  patch_block *patch_block::getFallthroughBlock() {
    patch_edge *ft = getFallthrough();
    if (ft && !ft->sinkEdge())
      return ft->trg();
    else
      return nullptr;
  }

  patch_edge *patch_block::getTarget() {
    for (PatchAPI::PatchEdge *t : targets()) {
      if (t->isCall() || (t->isBranch() && !t->isIndirect())) {
        return SCAST_EI(t);
      }
    }
    return nullptr;
  }

  bool patch_block::endsInCall() const {
    for (auto *e : block()->targets()) {
      if (e->isCall()) {
        return true;
      }
    }
    return false;
  }

  int patch_block::id() const {
    return llb()->id();
  }

  Address patch_block::GetBlockStartingAddress() {
    return llb()->start();
  }

  void patch_block::setNotAbruptEnd() {
    llb()->setAbruptEnd(false);
    std::vector<func_instance *> funcs;
    getFuncs(std::back_inserter(funcs));
    for (func_instance *f : funcs) {
      f->removeAbruptEnd(this);
    }
  }

  std::string patch_block::calleeName() {
    // How the heck do we do this again?
    return obj()->getCalleeName(this);
  }

  void patch_block::updateCallTarget(func_instance *func) {
    // Update a sink-typed call edge to
    // have an inter-module target
    //
    // Preserving original behavior on sink edges only
    //
    patch_edge *e = getTarget();
    if (!e)
      return;

    if (e->sinkEdge()) {
      PatchAPI::PatchModifier::redirect(e, func->entryBlock());
    } else {
      mal_printf("WARNING: tried to update the call target of a block "
                 "[%lx %lx) with a non-sink target %lx to %lx %s[%d]\n",
                 start(), end(), e->trg()->start(), func->addr(), FILE__, __LINE__);
    }
  }

  func_instance *patch_block::entryOfFunc() const {
    parse_block *b = SCAST_PB(llb());
    parse_func *e = b->getEntryFunc();
    if (!e)
      return nullptr;
    return obj()->findFunction(e);
  }

  bool patch_block::isFuncExit() const {
    parse_block *b = SCAST_PB(llb());
    return b->isExitBlock();
  }

  func_instance *patch_block::findFunction(ParseAPI::Function *p) {
    return obj()->findFunction(p);
  }

  parse_block *patch_block::llb() const {
    return SCAST_PB(block_);
  }

  void *patch_block::getPtrToInstruction(Address addr) const {
    if (addr < start())
      return nullptr;
    if (addr > end())
      return nullptr;
    return obj()->getPtrToInstruction(addr);
  }

  void patch_block::markModified() {
    std::vector<PatchAPI::PatchFunction *> funcs;
    getFuncs(std::back_inserter(funcs));
    for (auto *f : funcs) {
      f->markModified();
    }
  }

}}
