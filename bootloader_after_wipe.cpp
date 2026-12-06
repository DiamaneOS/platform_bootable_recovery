// SPDX-License-Identifier: Apache-2.0
// Copyright 2026 The DiamaneOS Project

#include "bootloader_after_wipe.h"

#include <fcntl.h>
#include <string.h>

#include <algorithm>

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/strings.h>
#include <android-base/unique_fd.h>

#include "bootloader_message/bootloader_message.h"

namespace {

// The request: these bytes, NUL included, at the start of the vendor space of
// misc, followed by zeros up to kRequestSize. The tools write them into the
// misc image of a factory image set.
constexpr char kRequest[] = "DiamaneOS bootloader after wipe";
constexpr size_t kRequestSize = 64;
static_assert(sizeof(kRequest) <= kRequestSize);

bool ReadRequest(const std::string& misc, char (&buffer)[kRequestSize]) {
  android::base::unique_fd fd(open(misc.c_str(), O_RDONLY | O_CLOEXEC));
  if (fd == -1) {
    PLOG(ERROR) << "Failed to open " << misc;
    return false;
  }
  if (!android::base::ReadFullyAtOffset(fd, buffer, kRequestSize, VENDOR_SPACE_OFFSET_IN_MISC)) {
    PLOG(ERROR) << "Failed to read the vendor space of " << misc;
    return false;
  }
  return true;
}

}  // namespace

bool TakeBootloaderAfterWipe(const std::vector<std::string>& args) {
  std::string err;
  const std::string misc = get_bootloader_message_blk_device(&err);
  if (misc.empty()) {
    LOG(ERROR) << "No misc partition: " << err;
    return false;
  }

  char request[kRequestSize] = {};
  if (!ReadRequest(misc, request) || memcmp(request, kRequest, sizeof(kRequest)) != 0) {
    return false;
  }

  // A request that cannot be cleared is not followed, so it never applies twice.
  const char zeros[kRequestSize] = {};
  if (!write_misc_partition(zeros, sizeof(zeros), misc, VENDOR_SPACE_OFFSET_IN_MISC, &err)) {
    LOG(ERROR) << "Failed to clear the bootloader-after-wipe request: " << err;
    return false;
  }

  // The bootloader's lock and unlock wipe fills only the recovery field of the
  // boot message, with --wipe_data, a --reason and a --locale. Android's wipe
  // requests carry the same arguments, but always with the boot-recovery
  // command, so an empty command tells the two apart.
  bootloader_message boot = {};
  if (!read_bootloader_message_from(&boot, misc, &err)) {
    LOG(ERROR) << "Failed to read the boot message: " << err;
    return false;
  }
  const bool from_bootloader = boot.command[0] == '\0';
  const bool wipe = std::find(args.begin(), args.end(), "--wipe_data") != args.end();
  const bool only_wipe = args.size() > 1 && std::all_of(args.begin() + 1, args.end(),
      [](const std::string& arg) {
        return arg == "--wipe_data" || android::base::StartsWith(arg, "--reason=") ||
               android::base::StartsWith(arg, "--locale=");
      });
  if (!from_bootloader || !wipe || !only_wipe) {
    LOG(INFO) << "Cleared the bootloader-after-wipe request without using it";
    return false;
  }
  LOG(INFO) << "The bootloader asked for this wipe: restarting into the bootloader afterwards";
  return true;
}
