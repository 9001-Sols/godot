/**************************************************************************/
/*  test_hashfuncs.cpp                                                    */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "tests/test_macros.h"

TEST_FORCE_LINK(test_hashfuncs)

#include "core/os/memory.h"
#include "core/os/os.h"
#include "core/templates/hashfuncs.h"

#include <cstring>

namespace TestHashFuncs {

TEST_CASE("[HashFuncs] Murmur3 preserves the original buffer hash") {
	// Offset by a byte to exercise unaligned blocks. Repeated bytes make the
	// block fixtures independent of native byte order.
	alignas(uint32_t) const uint8_t data[] = { 0, 11, 11, 11, 11, 55, 66, 77 };
	const uint32_t expected[] = {
		0xa38161af,
		0x499c68db,
		0x5ef500a3,
		0xb3c6c0b8,
		0x6b78628f,
		0xfd4ff16e,
		0x98923bfe,
		0x1d8a14c8,
	};
	for (size_t length = 0; length < sizeof(data); length++) {
		CHECK(hash_murmur3_buffer(data + 1, length) == expected[length]);
	}
}

// Run explicitly with --test --no-skip --test-case="*Murmur3 hashes more than 2 GiB*".
TEST_CASE_PENDING("[HashFuncs] Murmur3 hashes more than 2 GiB") {
	constexpr size_t length = (size_t(1) << 31) + 3;
	const int64_t free_memory = OS::get_singleton()->get_memory_info().get("free", -1);
	REQUIRE_MESSAGE(free_memory >= int64_t(length), "This test requires more than 2 GiB of free memory.");

	uint8_t *buffer = static_cast<uint8_t *>(memalloc(length));
	REQUIRE(buffer != nullptr);
	memset(buffer, 0, length);
	buffer[length - 1] = 0x5a;

	uint32_t expected = HASH_MURMUR3_SEED;
	for (size_t i = 0; i < length / 4; i++) {
		expected = hash_murmur3_one_32(0, expected);
	}
	const uint32_t tail = hash_rotl32(uint32_t(0x5a0000) * 0xcc9e2d51, 15) * 0x1b873593;
	expected = hash_fmix32(expected ^ tail ^ uint32_t(length));
	CHECK(hash_murmur3_buffer(buffer, length) == expected);
	memfree(buffer);
}

} // namespace TestHashFuncs
