#include "M88k.h"
#include "clang/Basic/Builtins.h"
#include "clang/Basic/Diagnostic.h"
#include "clang/Basic/TargetBuiltins.h"
#include "llvm/ADT/StringExtras.h"
#include "llvm/ADT/StringRef.h"
#include "llvm/ADT/StringSwitch.h"
#include "llvm/TargetParser/TargetParser.h"
#include <cstdint>
#include <cstring>
#include <limits>
#include <optional>

using namespace clang;
using namespace clang::targets;

M88kTargetInfo::M88kTargetInfo(const llvm::Triple &Triple,
                               const TargetOptions &Opts)
    : TargetInfo(Triple), TargetOpts(Opts) {

    std::string Layout = "";

    // M88k is Big Endian
    Layout += "E";

    Layout += "-m:e";

    // M88k pointers are always 32 bit
    Layout += "-p:32:32:32";

    // M88k integer data types
    Layout += "-i1:8:8-i8:8:8-i16:16:16-i32:32:32-i64:64:64";

    // FIXME: Should be hardware FP forced?
    Layout += "-f32:32:32-f64:64:64";

    // 16-bit glob align
    Layout += "-a:8:16";

    // Integer registers are 32bits
    Layout += "-n32";

    resetDataLayout(Layout);

    SizeType = UnsignedLong;
    PtrDiffType = SignedInt;
    IntPtrType = SignedInt;
    IntMaxType = SignedLongLong;
    Int64Type = SignedLongLong;
}

bool M88kTargetInfo::setCPU(const std::string &Name) {
    StringRef N = Name;

    CPU = llvm::StringSwitch<CPUKind>(N)
              .Case("generic", CK_88000)
              .Case("mc88000", CK_88000)
              .Case("mc88100", CK_88100)
              .Case("mc88110", CK_88110)
              .Default(CK_Unknown);

    return CPU != CK_Unknown;
}

void M88kTargetInfo::getTargetDefines(const LangOptions &Opts,
                                      MacroBuilder &Builder)
const {
    using llvm::Twine;

    Builder.defineMacro("__m88k__");

    Builder.defineMacro("__m88k");

    // For sub-architecture
    switch (CPU) {
    case CK_88000:
        Builder.defineMacro("__mc88000__");
        break;
    case CK_88100:
        Builder.defineMacro("__mc88100__");
        break;
    case CK_88110:
        Builder.defineMacro("__mc88110__");
        break;
    default:
        break;
    }
}

ArrayRef<Builtin::Info> M88kTargetInfo::getTargetBuiltins() const {
    // FIXME: Implement.
    return std::nullopt;
}

bool M88kTargetInfo::hasFeature(StringRef Feature) const {
    return Feature == "M88000";
}

ArrayRef<const char *> M88kTargetInfo::getGCCRegNames() const {
    static const char *const GCCRegNames[] = {
        // General Purpose Registers
        "%r0",  "%r1",  "%r2",  "%r3",  "%r4",  "%r5",  "%r6",  "%r7",
        "%r8",  "%r9",  "%r10", "%r11", "%r12", "%r13", "%r14", "%r15",
        "%r16", "%r17", "%r18", "%r19", "%r20", "%r21", "%r22", "%r23",
        "%r24", "%r25", "%r26", "%r27", "%r28", "%r29", "%r30", "%r31"
    };

    return llvm::ArrayRef(GCCRegNames);
}

ArrayRef<TargetInfo::GCCRegAlias> M88kTargetInfo::getGCCRegAliases() const {
    // No aliases.
    return std::nullopt;
}

std::string_view M88kTargetInfo::getClobbers() const {
    return "";
}

static constexpr llvm::StringLiteral ValidCPUNames[] = {
    {"generic"},
    {"mc88000"},
    {"mc88100"},
    {"mc88110"}
};

bool M88kTargetInfo::isValidCPUName(StringRef Name) const {
    return llvm::is_contained(ValidCPUNames, Name);
}

void M88kTargetInfo::fillValidCPUList(
    SmallVectorImpl<StringRef> &Values) const {
        Values.append(std::begin(ValidCPUNames),
        std::end(ValidCPUNames));
}

bool M88kTargetInfo::validateAsmConstraint(const char *&Name,
                                           TargetInfo::ConstraintInfo &info) const {
    switch (*Name) {
    case 'a': // Address register
    case 'd': // Data register
    case 'f': // Floating point register
        info.setAllowsRegister();
        return true;
    case 'K': // The constant 1
    case 'L': // Constant of range -1^20 .. 1^19
    case 'M': // Constant of range 1 .. 4:
        // FIXME: info.setRequiresImmediate(?, ?);
        return true;
    }

    return false;
}

TargetInfo::BuiltinVaListKind M88kTargetInfo::getBuiltinVaListKind() const {
  return TargetInfo::VoidPtrBuiltinVaList;
}
