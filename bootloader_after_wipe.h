// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 The DiamaneOS Project

#pragma once

#include <string>
#include <vector>

// The install leaves a one-shot request in the vendor space of misc. When it is
// there, a wipe that the bootloader asked for ends in the bootloader instead of
// Android. Reading the request clears it, whatever the arguments.
//
// Returns true when the request was there and the boot message is the
// bootloader's wipe request: no command, and |args| only --wipe_data, --reason
// and --locale. Android's wipe requests always carry the boot-recovery command.
bool TakeBootloaderAfterWipe(const std::vector<std::string>& args);
