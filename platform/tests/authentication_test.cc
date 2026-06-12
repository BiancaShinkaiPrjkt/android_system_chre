/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <gtest/gtest.h>
#include <vector>

#include "chre/platform/shared/authentication.h"
#include "mbedtls/sha256.h"

namespace chre {
extern const uint8_t kSignedBinary[4107];
}  // namespace chre

TEST(AuthenticationTest, SuccessCase) {
  void *realBinaryStart = nullptr;
  EXPECT_TRUE(chre::authenticateBinaryCommon(
      chre::kSignedBinary, sizeof(chre::kSignedBinary), &realBinaryStart));
  EXPECT_EQ(realBinaryStart, chre::kSignedBinary + 0x1000);
}

TEST(AuthenticationTest, TooShortBinary) {
  void *realBinaryStart = nullptr;
  EXPECT_FALSE(chre::authenticateBinaryCommon(chre::kSignedBinary, 0x1000,
                                              &realBinaryStart));
}

TEST(AuthenticationTest, MismatchedMagic) {
  std::vector<uint8_t> buffer(
      chre::kSignedBinary, chre::kSignedBinary + sizeof(chre::kSignedBinary));
  buffer[0x400] ^= 0xFF;  // Corrupt magic (first byte of magic)
  void *realBinaryStart = nullptr;
  EXPECT_FALSE(chre::authenticateBinaryCommon(buffer.data(), buffer.size(),
                                              &realBinaryStart));
}

TEST(AuthenticationTest, UnsupportedVersion) {
  std::vector<uint8_t> buffer(
      chre::kSignedBinary, chre::kSignedBinary + sizeof(chre::kSignedBinary));
  buffer[0x404] = 2;  // Corrupt version (expected 1)
  void *realBinaryStart = nullptr;
  EXPECT_FALSE(chre::authenticateBinaryCommon(buffer.data(), buffer.size(),
                                              &realBinaryStart));
}

TEST(AuthenticationTest, MismatchedLength) {
  void *realBinaryStart = nullptr;
  // Pass wrong size argument (expected sizeof(kSignedBinary))
  EXPECT_FALSE(chre::authenticateBinaryCommon(
      chre::kSignedBinary, sizeof(chre::kSignedBinary) - 1, &realBinaryStart));
}

TEST(AuthenticationTest, UntrustedPublicKey) {
  std::vector<uint8_t> buffer(
      chre::kSignedBinary, chre::kSignedBinary + sizeof(chre::kSignedBinary));
  buffer[0x200] ^= 0xFF;  // Corrupt public key in header
  void *realBinaryStart = nullptr;
  EXPECT_FALSE(chre::authenticateBinaryCommon(buffer.data(), buffer.size(),
                                              &realBinaryStart));
}

TEST(AuthenticationTest, IncorrectHash) {
  std::vector<uint8_t> buffer(
      chre::kSignedBinary, chre::kSignedBinary + sizeof(chre::kSignedBinary));
  buffer[0x1000] ^= 0xFF;  // Corrupt binary data (hash will mismatch)
  void *realBinaryStart = nullptr;
  EXPECT_FALSE(chre::authenticateBinaryCommon(buffer.data(), buffer.size(),
                                              &realBinaryStart));
}

TEST(AuthenticationTest, SignatureVerificationFails) {
  std::vector<uint8_t> buffer(
      chre::kSignedBinary, chre::kSignedBinary + sizeof(chre::kSignedBinary));

  // Modify binary data
  buffer[0x1000] ^= 0xFF;

  // Recalculate hash to bypass hash check
  uint8_t newHash[32];
  mbedtls_sha256(buffer.data() + 0x1000, buffer.size() - 0x1000, newHash, 0);
  memcpy(buffer.data() + 0x420, newHash,
         32);  // Update hash in headerInfo (binarySha256 is at offset 0x420)

  // Should fail at signature verification because header changed
  void *realBinaryStart = nullptr;
  EXPECT_FALSE(chre::authenticateBinaryCommon(buffer.data(), buffer.size(),
                                              &realBinaryStart));
}
