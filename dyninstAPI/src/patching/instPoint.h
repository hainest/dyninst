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

#ifndef DYNINSTAPI_PATCHING_INSTPOINT_H
#define DYNINSTAPI_PATCHING_INSTPOINT_H

#include "addressSpace.h"
#include "Instruction.h"
#include "PatchCommon.h"
#include "Point.h"
#include "registers/LivenessSet.h"

#include <string>

class func_instance;
class baseTramp;
class DynPointMaker;

namespace Dyninst { namespace DyninstAPI {

  class patch_edge;
  class patch_block;

  class instPoint : public PatchAPI::Point {
    friend class ::DynPointMaker;

  public:
    static instPoint *funcEntry(func_instance *);

    static instPoint *funcExit(func_instance *, patch_block *exitPoint);

    // We can restrict instrumentation to a particular instance of a block, edge,
    // or instruction by additionally specifying a function for context.
    static instPoint *blockEntry(func_instance *, patch_block *);

    static instPoint *blockExit(func_instance *, patch_block *);

    static instPoint *edge(func_instance *, patch_edge *);

    static instPoint *preInsn(func_instance *, patch_block *, Address,
                              InstructionAPI::Instruction = {}, bool trusted = false);

    static instPoint *postInsn(func_instance *, patch_block *, Address,
                               InstructionAPI::Instruction = {}, bool trusted = false);

    static instPoint *preCall(func_instance *, patch_block *);

    static instPoint *postCall(func_instance *, patch_block *);

    static std::pair<instPoint *, instPoint *> getInstpointPair(instPoint *);

    static instPoint *fork(instPoint *parent, AddressSpace *as);

    baseTramp *tramp();

    AddressSpace *proc() const;

    func_instance *func() const;

    patch_block *block() const;

    patch_edge *edge() const;

    Address insnAddr() const {
      return addr_;
    }

    // This is for address tracking. If we're between blocks (e.g.,
    // post-call, function exit, or edge instrumentation) and thus
    // aren't strongly tied to a block give us the next block that
    // will execute. Unlike block(), this always works.
    patch_block *block_compat() const;

    Address addr_compat() const;

    LivenessSet liveRegisters();

    std::string format() const;

    virtual PatchAPI::InstancePtr
    pushBack(PatchAPI::SnippetPtr,
             PatchAPI::SnippetType type = PatchAPI::SnippetType::REGULAR) override;

    virtual PatchAPI::InstancePtr
    pushFront(PatchAPI::SnippetPtr,
              PatchAPI::SnippetType type = PatchAPI::SnippetType::REGULAR) override;

    void markModified();

    ~instPoint() override;

  private:
    LivenessSet liveRegs_;

    baseTramp *baseTramp_{};

    instPoint(Type, PatchAPI::PatchMgrPtr, func_instance *);

    // Call/exit site
    instPoint(Type, PatchAPI::PatchMgrPtr, func_instance *, patch_block *);

    // (possibly func context) block
    instPoint(Type, PatchAPI::PatchMgrPtr, patch_block *, func_instance *);

    // Insn
    instPoint(Type, PatchAPI::PatchMgrPtr, patch_block *, Address,
              InstructionAPI::Instruction, func_instance *);

    instPoint(Type, PatchAPI::PatchMgrPtr, patch_edge *, func_instance *);

    void calcLiveness();

    // Will fill in insn if it's NULL-equivalent
    static bool checkInsn(patch_block *, InstructionAPI::Instruction &insn, Address a);
  };

  PatchAPI::InstancePtr getChildInstance(PatchAPI::InstancePtr parentInstance,
                                         AddressSpace *childProc);

}}

#endif
