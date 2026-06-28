//===--- M88k.h - M88k-specific Tool Helpers -----------------*- C++-*-===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

#include "M88k.h"
#include "ToolChains/CommonArgs.h"
#include "clang/Driver/Driver.h"
#include "clang/Driver/DriverDiagnostic.h"
#include "clang/Driver/Options.h"
#include "llvm/ADT/SmallVector.h"
#include "llvm/ADT/StringSwitch.h"
#include "llvm/Option/ArgList.h"
#include "llvm/Support/Host.h"
#include "llvm/Support/Regex.h"
#include <optional>
#include <sstream>

using namespace clang::driver;
using namespace clang::driver::tools;
using namespace clang;
using namespace llvm::opt;

std::string m88k::getM88kTargetCPU(const ArgList &Args) {
    if (Arg *A = Args.getLastArg(clang::driver::options::OPT_mcpu_EQ)) {
        StringRef CPUName = A->getValue();

        if (CPUName == "native") {
            std::string CPU = std::string(llvm::sys::getHostCPUName());
        if (!CPU.empty() && CPU != "generic")
            return CPU;
        }

        if (CPUName == "common")
            return "generic";

        return llvm::StringSwitch<std::string>(CPUName)
            .Cases("mc88000", "m88000", "88000", "generic", "mc88000")
            .Cases("mc88100", "m88100", "88100", "mc88100")
            .Cases("mc88110", "m88110", "88110", "mc88110")
            .Default(CPUName.str());
    }

    if (Args.hasArg(clang::driver::options::OPT_m88000))
      return "M88000";
    if (Args.hasArg(clang::driver::options::OPT_m88100))
      return "M88100";
    if (Args.hasArg(clang::driver::options::OPT_m88110))
      return "M88110";

    return "";
}

static m88k::FloatABI getM88kFloatABI(const Driver &D, const ArgList &Args) {
    std::optional<m88k::FloatABI> ABI = std::nullopt;

    if (Arg *A = Args.getLastArg(options::OPT_msoft_float, options::OPT_mhard_float)) {
        // Software Floating Point
        if (A->getOption().matches(options::OPT_msoft_float))
            ABI = m88k::FloatABI::Soft;

        // Hardware Floating Point
        else if (A->getOption().matches(options::OPT_mhard_float))
            ABI = m88k::FloatABI::Hard;
    }

    return ABI == std::nullopt ? m88k::FloatABI::Hard : ABI.value();
}

void m88k::getM88kTargetFeatures(const Driver &D, const llvm::Triple &Triple,
                                 const ArgList &Args,
                                 std::vector<StringRef> &Features) {
   m88k::FloatABI FloatABI = getM88kFloatABI(D, Args);

   // FIXME: Ignore Software Floating Point (for now)
   if (FloatABI == m88k::FloatABI::Soft)
       Features.push_back("-hard-float");
}
