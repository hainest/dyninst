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

// $Id: instPoint.h,v 1.49 2008/09/08 16:44:04 bernat Exp $
// Defines class instPoint

#ifndef _INST_POINT_H_
#define _INST_POINT_H_

#include <string>
#include <utility>
#include <stdlib.h>
#include "dyninstAPI/src/codeRange.h"
#include "common/src/stats.h"
#include "bitArray.h"
#include "trampolines/baseTramp.h"
#include "dyntypes.h"
#include "Instruction.h"
#include "Point.h"
#include "Snippet.h"
#include "Relocation/DynPointMaker.h"
#include "Relocation/DynCommon.h"

class patch_function;
class baseTramp;

class instPoint;

namespace Dyninst {
   namespace ParseAPI {
      class Block;
   }
   namespace DyninstAPI {
     class patch_edge;
     class patch_block;
   }
}

using Dyninst::PatchAPI::PatchMgrPtr;

#include "Instruction.h"
#include "InstructionDecoder.h"

class instPoint : public Dyninst::PatchAPI::Point {
  friend class patch_function;
  friend class patch_block;
  friend class Dyninst::DyninstAPI::patch_edge;
  friend class DynPointMaker;
  public:

    // The compleat list of instPoint creation methods
    static instPoint *funcEntry(patch_function *);
    static instPoint *funcExit(patch_function *, Dyninst::DyninstAPI::patch_block *exitPoint);
    // Now with added context!
    // We can restrict instrumentation to a particular instance of a block, edge,
    // or instruction by additionally specifying a function for context.
    static instPoint *blockEntry(patch_function *, Dyninst::DyninstAPI::patch_block *);
    static instPoint *blockExit(patch_function *, Dyninst::DyninstAPI::patch_block *);
    static instPoint *edge(patch_function *, Dyninst::DyninstAPI::patch_edge *);
    static instPoint *preInsn(patch_function *,
                              Dyninst::DyninstAPI::patch_block *,
                              Dyninst::Address,
                              InstructionAPI::Instruction = InstructionAPI::Instruction(),
                              bool trusted = false);
    static instPoint *postInsn(patch_function *,
                               Dyninst::DyninstAPI::patch_block *, Dyninst::Address,
                               InstructionAPI::Instruction = InstructionAPI::Instruction(),
                               bool trusted = false);
    static instPoint *preCall(patch_function *,
                              Dyninst::DyninstAPI::patch_block *);
    static instPoint *postCall(patch_function *,
                               Dyninst::DyninstAPI::patch_block *);

    static std::pair<instPoint *, instPoint *> getInstpointPair(instPoint *);
    static instPoint *fork(instPoint *parent, AddressSpace *as);
    ~instPoint();

  private:
    instPoint(Type, PatchMgrPtr, patch_function *);
    // Call/exit site
    instPoint(Type, PatchMgrPtr, patch_function *, Dyninst::DyninstAPI::patch_block *);
    // (possibly func context) block
    instPoint(Type, PatchMgrPtr, Dyninst::DyninstAPI::patch_block *, patch_function *);
    // Insn
    instPoint(Type, PatchMgrPtr, Dyninst::DyninstAPI::patch_block *, Dyninst::Address, InstructionAPI::Instruction, patch_function *);
    instPoint(Type, PatchMgrPtr, Dyninst::DyninstAPI::patch_edge *, patch_function *);

  public:
    baseTramp *tramp();

    AddressSpace *proc() const;
    patch_function *func() const;
    Dyninst::DyninstAPI::patch_block *block() const;
    Dyninst::DyninstAPI::patch_edge *edge() const;

    // I'm commenting this out so that we don't reinvent the wheel.
    // instPoints have two types of addresses. The first is "instrument
    // before or after the insn at this addr". The second is a best guess
    // as to the _next_ address that will execute.

    //Address addr() const;
    Dyninst::Address insnAddr() const { return addr_; }

    // This is for address tracking... if we're between
    // blocks (e.g., post-call, function exit, or edge
    // instrumentation) and thus aren't strongly tied to
    // a block give us the next block that will execute.
    // Unlike block() above, this always works.
    Dyninst::DyninstAPI::patch_block *block_compat() const;
    Dyninst::Address addr_compat() const;

    bitArray liveRegisters();

    std::string format() const;

    virtual Dyninst::PatchAPI::InstancePtr pushBack(Dyninst::PatchAPI::SnippetPtr,
                                                    Dyninst::PatchAPI::SnippetType type = Dyninst::PatchAPI::SnippetType::REGULAR);
    virtual Dyninst::PatchAPI::InstancePtr pushFront(Dyninst::PatchAPI::SnippetPtr,
                                                     Dyninst::PatchAPI::SnippetType type = Dyninst::PatchAPI::SnippetType::REGULAR);

    void markModified();

 private:

    bitArray liveRegs_;
    void calcLiveness();
    // Will fill in insn if it's NULL-equivalent
    static bool checkInsn(Dyninst::DyninstAPI::patch_block *,
                          InstructionAPI::Instruction &insn,
                          Dyninst::Address a);

    baseTramp *baseTramp_;
};

#define IPCONV(p) (static_cast<instPoint *>(p))


Dyninst::PatchAPI::InstancePtr getChildInstance(Dyninst::PatchAPI::InstancePtr parentInstance,
                                                AddressSpace *childProc);


#endif /* _INST_POINT_H_ */
