/***************************************************************************
 *
 * Project         _____    __   ____   _      _
 *                (  _  )  /__\ (_  _)_| |_  _| |_
 *                 )(_)(  /(__)\  )( (_   _)(_   _)
 *                (_____)(__)(__)(__)  |_|    |_|
 *
 *
 * Copyright 2018-present, Leonid Stryzhevskyi <lganzzzo@gmail.com>
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 ***************************************************************************/

#include "Base64Test.hpp"

#include "oatpp/encoding/Base64.hpp"
#include "oatpp/base/Log.hpp"

namespace oatpp { namespace test { namespace encoding {
  
void Base64Test::onRun() {

  oatpp::String message = "oat++ web framework";
  oatpp::String messageEncoded = "b2F0Kysgd2ViIGZyYW1ld29yaw==";
  
  {
    oatpp::String encoded = oatpp::encoding::Base64::encode(message);
    OATPP_LOGv(TAG, "encoded='{}'", encoded->c_str())
    OATPP_ASSERT(encoded == messageEncoded)
    oatpp::String decoded = oatpp::encoding::Base64::decode(encoded);
    OATPP_ASSERT(message == decoded)
  }
  
  {
    oatpp::String encoded = oatpp::encoding::Base64::encode(message, oatpp::encoding::Base64::ALPHABET_BASE64_URL_SAFE);
    OATPP_LOGv(TAG, "encoded='{}'", encoded->c_str())
    oatpp::String decoded = oatpp::encoding::Base64::decode(encoded, oatpp::encoding::Base64::ALPHABET_BASE64_URL_SAFE_AUXILIARY_CHARS);
    OATPP_ASSERT(message == decoded)
  }

  // SECURITY: Verify truncated Base64 input is rejected (silent truncation fix)

  // Test: posDiff == 1 — mathematically impossible (1 leftover char)
  {
    bool caught = false;
    try {
      oatpp::encoding::Base64::decode("Y", 1);  // "Y" = 1 char, impossible
    } catch (const oatpp::encoding::Base64::DecodingError& e) {
      caught = true;
      OATPP_LOGv(TAG, "Correctly rejected 1-char input: {}", e.what())
    }
    OATPP_ASSERT(caught)
  }

  // Test: posDiff == 2 — truncated (missing 2 chars + padding)
  // Original "ab" → "YWI=" (4 chars), truncated to "YW" (2 chars)
  {
    bool caught = false;
    try {
      oatpp::encoding::Base64::decode("YW", 2);  // Missing padding '=='
    } catch (const oatpp::encoding::Base64::DecodingError& e) {
      caught = true;
      OATPP_LOGv(TAG, "Correctly rejected truncated 2-char input: {}", e.what())
    }
    OATPP_ASSERT(caught)
  }

  // Test: posDiff == 3 — truncated (missing 1 char + padding)
  // Original "abc" → "YWJj" (4 chars), truncated to "YWJ" (3 chars)
  {
    bool caught = false;
    try {
      oatpp::encoding::Base64::decode("YWJ", 3);  // Missing padding '='
    } catch (const oatpp::encoding::Base64::DecodingError& e) {
      caught = true;
      OATPP_LOGv(TAG, "Correctly rejected truncated 3-char input: {}", e.what())
    }
    OATPP_ASSERT(caught)
  }

  // Test: Properly padded input still works
  {
    oatpp::String decoded = oatpp::encoding::Base64::decode("YWI=");  // "ab"
    OATPP_ASSERT(decoded->size() == 2)
    OATPP_ASSERT(decoded == "ab")
  }

  // Test: Input with no padding needed (4-char multiple) still works
  {
    oatpp::String decoded = oatpp::encoding::Base64::decode("YWJj");  // "abc"
    OATPP_ASSERT(decoded->size() == 3)
    OATPP_ASSERT(decoded == "abc")
  }

  // Test: isBase64String returns false for truncated input
  {
    OATPP_ASSERT(!oatpp::encoding::Base64::isBase64String("YW", 2))
    OATPP_ASSERT(!oatpp::encoding::Base64::isBase64String("YWJ", 3))
    OATPP_ASSERT(!oatpp::encoding::Base64::isBase64String("Y", 1))
    OATPP_ASSERT(oatpp::encoding::Base64::isBase64String("YWI=", 4))
    OATPP_ASSERT(oatpp::encoding::Base64::isBase64String("YWJj", 4))
  }

}
  
}}}
