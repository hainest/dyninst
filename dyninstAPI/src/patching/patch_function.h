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

#ifndef DYNINSTAPI_PATCHING_PATCH_FUNCTION_H
#define DYNINSTAPI_PATCHING_PATCH_FUNCTION_H

#include "PatchCFG.h"
#include "Relocation/DynCommon.h"
#include "Variable.h"
#include "parsing/parse_func.h"
#include "patching/instPoint.h"
#include "patching/patch_block.h"
#include "patching/patch_edge.h"
#include "stackanalysis.h"

#if defined(cap_stack_mods)
#include "StackMod.h"
#include "StackMod/OffsetVector.h"
#include "StackMod/StackAccess.h"
#include "StackMod/StackLocation.h"
#include "StackMod/TMap.h"
#endif

#include <list>
#include <map>
#include <set>
#include <string>
#include <vector>

class mapped_module;
class instPoint;

typedef enum callType {
  unknown_call,
  cdecl_call,
  stdcall_call,
  fastcall_call,
  thiscall_call
} callType;

class patch_function : public patchTarget, public Dyninst::PatchAPI::PatchFunction {
  friend class Dyninst::DyninstAPI::patch_block;
  friend class Dyninst::DyninstAPI::patch_edge;
  friend class instPoint;

public:
  patch_function(parse_func *f, Address baseAddr, mapped_module *mod);

  patch_function(const patch_function *parent, mapped_module *child_mod);

  ~patch_function();

  ////////////////////////////////////////////////
  // Passthrough functions.
  ////////////////////////////////////////////////
  // To minimize wasted memory (since there will be many copies of
  // this function) we make most methods passthroughs to the original
  // parsed version.
  string symTabName() const {
    return ifunc()->symTabName();
  }
  string prettyName() const {
    return ifunc()->prettyName();
  }
  string typedName() const {
    return ifunc()->typedName();
  }
  string name() const {
    return symTabName();
  }
  SymtabAPI::Aggregate::name_iter symtab_names_begin() const {
    return ifunc()->symtab_names_begin();
  }
  SymtabAPI::Aggregate::name_iter symtab_names_end() const {
    return ifunc()->symtab_names_end();
  }
  SymtabAPI::Aggregate::name_iter pretty_names_begin() const {
    return ifunc()->pretty_names_begin();
  }
  SymtabAPI::Aggregate::name_iter pretty_names_end() const {
    return ifunc()->pretty_names_end();
  }
  SymtabAPI::Aggregate::name_iter typed_names_begin() const {
    return ifunc()->typed_names_begin();
  }
  SymtabAPI::Aggregate::name_iter typed_names_end() const {
    return ifunc()->typed_names_end();
  }

  void addSymTabName(const std::string name, bool isPrimary = false);
  void addPrettyName(const std::string name, bool isPrimary = false);

  Address getPtrAddress() const {
    return ptrAddr_;
  }
  parse_func *ifunc() const {
    return SCAST_PF(func_);
  }
  mapped_module *mod() const {
    return mod_;
  }
  mapped_object *obj() const;
  AddressSpace *proc() const;
  std::string format() const;

  ////////////////////////////////////////////////
  // CFG and other function body methods
  ////////////////////////////////////////////////
  struct BlockInstanceAddrCompare {
    bool operator()(Dyninst::DyninstAPI::patch_block *const &b1,
                    Dyninst::DyninstAPI::patch_block *const &b2) const {
      return (b1->start() < b2->start());
    }
  };

  using BlockSet = std::set<Dyninst::DyninstAPI::patch_block *, BlockInstanceAddrCompare>;

  Dyninst::DyninstAPI::patch_block *entryBlock();

  /* BEGIN Kevin's defensive mode stuff */

  // Blocks that have a sink target, essentially
  const BlockSet &unresolvedCF();

  // Blocks where we provisionally stopped parsing because things looked weird.
  const BlockSet &abruptEnds();

  // if no better choice
  Dyninst::DyninstAPI::patch_block *
  setNewEntry(Dyninst::DyninstAPI::patch_block *def,
              std::set<Dyninst::DyninstAPI::patch_block *> &deadBlocks);

  bool isSignalHandler() {
    return handlerFaultAddr_ != 0;
  }
  Address getHandlerFaultAddr() {
    return handlerFaultAddr_;
  }
  Address getHandlerFaultAddrAddr() {
    return handlerFaultAddrAddr_;
  }
  void setHandlerFaultAddr(Address fa);
  void setHandlerFaultAddrAddr(Address faa, bool set);
  void triggerModified();

  /* END Kevin's defensive mode stuff */

  Dyninst::DyninstAPI::patch_block *getBlockByEntry(const Address addr);
  // get all blocks that contain the given address
  bool getBlocks(const Address addr, std::set<Dyninst::DyninstAPI::patch_block *> &blks);
  // Get the block with an instruction that starts at addr
  Dyninst::DyninstAPI::patch_block *getBlock(const Address addr);

  Offset addrToOffset(const Address addr) const;

  bool hasNoStackFrame() const {
    return ifunc()->hasNoStackFrame();
  }
  bool savesFramePointer() const {
    return ifunc()->savesFramePointer();
  }

  patch_function *getNoPowerPreambleFunc() {
    return _noPowerPreambleFunc;
  }
  void setNoPowerPreambleFunc(patch_function *f) {
    _noPowerPreambleFunc = f;
  }
  patch_function *getPowerPreambleFunc() {
    return _powerPreambleFunc;
  }
  void setPowerPreambleFunc(patch_function *f) {
    _powerPreambleFunc = f;
  }

  ////////////////////////////////////////////////
  // Legacy/inter-module calls. Arguably should be an
  // interprocedural edge, but I expect that would
  // break all manner of things
  ////////////////////////////////////////////////
  patch_function *findCallee(Dyninst::DyninstAPI::patch_block *callBlock);

  bool isInstrumentable();

  Address get_address() const;
  unsigned get_size() const;
  unsigned footprint();
  std::string get_name() const;

  ////////////////////////////////////////////////
  // Code overlapping
  ////////////////////////////////////////////////
  // Get all functions that "share" the block. Actually, the
  // Dyninst::DyninstAPI::patch_block will not be shared (they are per function),
  // but the underlying parse_block records the sharing status.
  // So dodge through to the image layer and find out that info.
  // Returns true if such functions exist.
  bool getSharingFuncs(Dyninst::DyninstAPI::patch_block *b,
                       std::set<patch_function *> &funcs);

  // The same, but for any function that overlaps with any of
  // our basic blocks.
  // OPTIMIZATION: we're not checking all blocks, only an exit
  // point; this _should_ work :) but needs to change if we
  // ever do flow-sensitive parsing
  bool getSharingFuncs(std::set<patch_function *> &funcs);

  // Slower version of the above that also finds functions that occupy
  // the same address range, even if they do not share blocks - this can
  // be caused by overlapping but disjoint assembly sequences
  bool getOverlappingFuncs(std::set<patch_function *> &funcs);
  bool getOverlappingFuncs(Dyninst::DyninstAPI::patch_block *b,
                           std::set<patch_function *> &funcs);

  ////////////////////////////////////////////////
  // Misc
  ////////////////////////////////////////////////

  void debugPrint() const;

  unsigned getNumDynamicCalls();

  // Fill the <callers> vector with pointers to the statically-determined
  // list of functions that call this function.
  template <class OutputIterator>
  void getCallerBlocks(OutputIterator result);

  template <class OutputIterator>
  void getCallerFuncs(OutputIterator result);

  bool getLiveCallerBlocks(
      const std::set<Dyninst::DyninstAPI::patch_block *> &deadBlocks,
      const std::list<patch_function *> &deadFuncs,
      std::map<Address, vector<Dyninst::DyninstAPI::patch_block *>> &output_stubs);

#if defined(DYNINST_HOST_ARCH_POWER) || defined(DYNINST_HOST_ARCH_AARCH64)
  bool savesReturnAddr() const {
    return ifunc()->savesReturnAddr();
  }
#endif

#if defined(os_windows)
  // Calling convention for this function
  callType patch_function::getCallingConvention();
  int getParamSize() {
    return paramSize;
  }
  void setParamSize(int s) {
    paramSize = s;
  }
#endif

  // So we can assert(consistency());
  bool consistency() const;

  // Wrappers for patchapi findPoints to find a single instPoint
  instPoint *funcEntryPoint(bool create);
  instPoint *funcExitPoint(Dyninst::DyninstAPI::patch_block *blk, bool create);
  instPoint *preCallPoint(Dyninst::DyninstAPI::patch_block *blk, bool create);
  instPoint *postCallPoint(Dyninst::DyninstAPI::patch_block *blk, bool create);
  instPoint *blockEntryPoint(Dyninst::DyninstAPI::patch_block *blk, bool create);
  instPoint *blockExitPoint(Dyninst::DyninstAPI::patch_block *b, bool create);
  instPoint *preInsnPoint(Dyninst::DyninstAPI::patch_block *b, Address a,
                          InstructionAPI::Instruction insn, bool trusted, bool create);
  instPoint *postInsnPoint(Dyninst::DyninstAPI::patch_block *b, Address a,
                           InstructionAPI::Instruction insn, bool trusted, bool create);
  instPoint *edgePoint(Dyninst::DyninstAPI::patch_edge *eg, bool create);

  // Wrappers for patchapi findPoints to find all instPoints w/ certain type
  typedef std::vector<instPoint *> Points;
  void funcExitPoints(Points *);
  void callPoints(Points *);
  void blockInsnPoints(Dyninst::DyninstAPI::patch_block *, Points *);
  void edgePoints(Points *);

  // Function wrapping
  bool addSymbolsForCopy();
  bool updateRelocationsToSym(Dyninst::SymtabAPI::Symbol *oldsym,
                              Dyninst::SymtabAPI::Symbol *newsym);
  Dyninst::SymtabAPI::Symbol *getWrapperSymbol();
  Dyninst::SymtabAPI::Symbol *getRelocSymbol();
  void createWrapperSymbol(Address entry, std::string name);

  static void destroy(patch_function *f);

  void removeBlock(Dyninst::DyninstAPI::patch_block *block);

  void split_block_cb(Dyninst::DyninstAPI::patch_block *b1,
                      Dyninst::DyninstAPI::patch_block *b2);

  virtual void markModified();

#if defined(cap_stack_mods)
  // Stack modification
  void addParam(Dyninst::SymtabAPI::localVar *p) {
    _params.insert(p);
  }
  void addVar(Dyninst::SymtabAPI::localVar *v) {
    _vars.insert(v);
  }
  std::set<Dyninst::SymtabAPI::localVar *> getParams() const {
    return _params;
  }
  std::set<Dyninst::SymtabAPI::localVar *> getVars() const {
    return _vars;
  }

  void setStackMod(bool b) {
    _hasStackMod = b;
  }
  bool hasStackMod() const {
    return _hasStackMod;
  }

  void addMod(StackMod *m, TMap *tMap);
  void removeMod(StackMod *m);
  std::set<StackMod *> *getMods() const {
    return _modifications;
  }
  void printMods() const;

  Accesses *getAccesses(Address addr);

  void setCanary(bool b) {
    _hasCanary = b;
  }
  bool hasCanary() {
    return _hasCanary;
  }

  bool hasRandomize() {
    return _randomizeStackFrame;
  }

  bool hasOffsetVector() const {
    return _processedOffsetVector;
  }
  bool hasValidOffsetVector() const {
    return _validOffsetVector;
  }
  bool createOffsetVector();
  OffsetVector *getOffsetVector() const {
    return _offVec;
  }

  TMap *getTMap() const {
    return _tMap;
  }
  void replaceTMap(TMap *newTMap) {
    _tMap = newTMap;
  }

  std::map<Address, StackAccess *> *getDefinitionMap() {
    return _definitionMap;
  }

  bool randomize(TMap *tMap, bool seeded = false, int seed = -1);
  void freeStackMod();

#endif

  bool operator<(patch_function &rhs) {
    return addr() < rhs.addr();
  }

private:
  // helper func for Dyninst::DyninstAPI::patch_block::setNotAbruptEnd(), do not call
  // directly
  void removeAbruptEnd(const Dyninst::DyninstAPI::patch_block *);

  // Absolute address of the function descriptor, if exists
  Address ptrAddr_;

  mapped_module *mod_;

  ///////////////////// CFG and function body
  BlockSet unresolvedCF_;
  BlockSet abruptEnds_;

  // num func blocks when calculated
  size_t prevBlocksAbruptEnds_;

  /* if this is a signal handler, faultAddr_ is
    set to -1, or to the address of the fault
    that last caused the handler to be invoked. */
  Address handlerFaultAddr_;
  Address handlerFaultAddrAddr_;

  void addblock_instance(Dyninst::DyninstAPI::patch_block *instance);

#if defined(os_windows)
  callType callingConv;
  int paramSize;
#endif

  Dyninst::SymtabAPI::Symbol *wrapperSym_;

#if defined(cap_stack_mods)
  // Stack modification
  bool createOffsetVector_Symbols();

  bool createOffsetVector_Analysis(ParseAPI::Function *func, ParseAPI::Block *block,
                                   InstructionAPI::Instruction insn, Address addr);

  bool addToOffsetVector(StackAnalysis::Height off, int size,
                         StackAccess::StackAccessType type, bool isRegisterHeight,
                         ValidPCRange *valid, MachRegister reg = MachRegister());

  void createTMap_internal(StackMod *mod, StackLocation *loc, TMap *tMap);
  void createTMap_internal(StackMod *mod, TMap *tMap);

  std::set<Dyninst::SymtabAPI::localVar *> _params;
  std::set<Dyninst::SymtabAPI::localVar *> _vars;
  bool _hasDebugSymbols;

  bool _hasStackMod;
  std::set<StackMod *> *_modifications;

  bool _seeded;
  int _seed;
  bool _randomizeStackFrame;
  bool _hasCanary;

  bool _processedOffsetVector;
  bool _validOffsetVector;
  OffsetVector *_offVec;
  set<tmpObject, less_tmpObject> *_tmpObjects;

  // Records transformations to known stack locations and stack pointers due to
  // stack modifications.
  TMap *_tMap;

  // Records known accesses to stack locations (so we can determine how to
  // modify the accesses for stack modifications).
  std::map<Address, Accesses *> *_accessMap;

  // Records stack pointer definitions that need to be modified for stack
  // modifications.
  std::map<Address, StackAccess *> *_definitionMap;
#endif
  patch_function *_noPowerPreambleFunc;
  patch_function *_powerPreambleFunc;
};

template <class OutputIterator>
void patch_function::getCallerBlocks(OutputIterator result) {
  if (!ifunc() || !ifunc()->entryBlock())
    return;
  const PatchBlock::edgelist &ins = entryBlock()->sources();
  for (PatchBlock::edgelist::const_iterator iter = ins.begin(); iter != ins.end();
       ++iter) {
    if ((*iter)->type() == ParseAPI::CALL) {
      *result = SCAST_EI(*iter)->src();
      ++result;
    }
  }
}

template <class OutputIterator>
void patch_function::getCallerFuncs(OutputIterator result) {
  std::set<Dyninst::DyninstAPI::patch_block *> callerBlocks;
  getCallerBlocks(std::inserter(callerBlocks, callerBlocks.end()));
  for (std::set<Dyninst::DyninstAPI::patch_block *>::iterator iter = callerBlocks.begin();
       iter != callerBlocks.end(); ++iter) {
    (*iter)->getFuncs(result);
  }
}

#endif
