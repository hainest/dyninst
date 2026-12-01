#define DYNINST_CODEGEN_ARCH_X86_64

#include "BPatch.h"
#include "dyninstAPI/src/binaryEdit.h"
#include "dyninstAPI/src/debug.h"
#include "dyninstAPI/src/find_main.h"
#include "dyninstAPI/src/image.h"
#include "dyninstAPI/src/mapped_object.h"
#include "Symtab.h"

#include <array>
#include <iostream>
#include <vector>

namespace st = Dyninst::SymtabAPI;

static bool test_main_symbol(st::Symtab*, Dyninst::Address);
static bool test_symbols(st::Symtab*);

int main(int argc, char** argv) {
  if(argc != 3) {
    std::cerr << "Usage: " << argv[0] << " file_with_syms file_without_syms\n";
    return EXIT_FAILURE;
  }

  Dyninst::Address actual_main_addr{};
  {
    st::Symtab* symtab{};
    if(!st::Symtab::openFile(symtab, argv[1])) {
      std::cerr << "Unable to open " << argv[1] << "\n";
      return EXIT_FAILURE;
    }
    std::vector<st::Function*> funcs;
    symtab->findFunctionsByName(funcs, "main");
    actual_main_addr = funcs[0]->getFirstSymbol()->getOffset();
  }

  std::cout << "Actual main address is 0x" << std::hex << actual_main_addr << "\n";

  for(auto name : {argv[1], argv[2]}) {
    std::cout << "Checking " << name << "\n";

    BPatch bpatch;
    auto *edit = bpatch.openBinary(name);
    if(!edit) {
      std::cerr << "Failed to openBinary " << name << "\n";
      return EXIT_FAILURE;
    }

    auto *symtab = edit->lowlevel_edit()->getMappedObject()->parse_img()->getObject();

    // Ensure a 'main' symbol exists, is unique, and matches the value
    // from the symbol in the non-stripped binary
    if(!test_main_symbol(symtab, actual_main_addr)) {
      return EXIT_FAILURE;
    }

    // Ensure all required/added symbols are present
    if(!test_symbols(symtab)) {
      return EXIT_FAILURE;
    }
  }

  return EXIT_SUCCESS;
}

bool test_symbols(st::Symtab *symtab) {
  {
    std::vector<st::Symbol*> syms;
    symtab->getAllSymbols(syms);
    for(auto *s : syms) {
      std::cout << s->getMangledName() << " -- " << s->getOffset() << "\n";
    }
  }

  // These are required
  {
    static std::array<char const*, 2> symbols = {{
      "main", "_start"
    }};

    for(auto *sym : symbols) {
      std::vector<st::Symbol *> syms{};
      if(!symtab->findSymbol(syms, sym)) {
        std::cerr << "Didn't find '" << sym << "'\n";
        return false;
      }
    }
  }

  // These are only added if their corresponding section is present
  {
    struct sym_t {
      char const *section_name;
      char const *symbol_name;
      st::Symbol::SymbolType type;
    };
    static std::array<sym_t, 5> symbols = {{
      {".init", "_init", st::Symbol::SymbolType::ST_FUNCTION},
      {".fini", "_fini", st::Symbol::SymbolType::ST_FUNCTION},
      {".init_array", "__init_array", st::Symbol::SymbolType::ST_OBJECT},
      {".fini_array", "__fini_array", st::Symbol::SymbolType::ST_OBJECT},
      {".dynamic", "_DYNAMIC", st::Symbol::SymbolType::ST_OBJECT}
    }};

    for(auto sym : symbols) {
      st::Region *reg{};
      if(symtab->findRegion(reg, sym.section_name)) {
        std::vector<st::Symbol *> syms{};
        if(!symtab->findSymbol(syms, sym.symbol_name)) {
          std::cerr << "Didn't find '" << sym.symbol_name << "'\n";
          return false;
        }
        if(syms.size() != 1U) {
          std::cerr << "Found too many symbols for '" << sym.symbol_name << "'\n";
          return false;
        }
        if(syms[0]->getType() != sym.type) {
          std::cerr << "Incorrect type for '" << sym.symbol_name << "'\n"
                    << "expected '" << st::Symbol::symbolType2Str(sym.type) << "', "
                    << "got '" << st::Symbol::symbolType2Str(syms[0]->getType()) << "'\n";
          return false;
        }
      }
    }
  }
  return true;
}

bool test_main_symbol(st::Symtab* symtab, Dyninst::Address actual_main_addr) {
  std::vector<st::Function*> funcs;
  symtab->findFunctionsByName(funcs, "main");

  if(funcs.empty()) {
    std::cerr << "Didn't find 'main' in Symtab\n";
    return false;
  }

  if(funcs.size() > 1UL) {
    std::cerr << "Found more than one 'main' in Symtab: ";
    for(auto* f : funcs) {
      std::cerr << f->getName() << ", ";
    }
    std::cerr << "\n";
    return false;
  }

  auto main_addr = funcs[0]->getFirstSymbol()->getOffset();

  if(main_addr != actual_main_addr) {
    std::cerr << "Addresses don't match: Symtab=0x" << std::hex << actual_main_addr << ", image=0x" << main_addr
              << "\n";
    return false;
  }

  return true;
}
