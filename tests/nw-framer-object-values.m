/*
 This file is part of Darling.

 Copyright (C) 2026 Darling contributors

 Darling is free software: you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation, either version 3 of the License, or
 (at your option) any later version.

 Darling is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with Darling.  If not, see <http://www.gnu.org/licenses/>.
*/

// Object values of the messages and options of custom protocols. The same source runs on macOS and on Darling.

#import <Foundation/Foundation.h>
#include <Network/Network.h>
#include <stdio.h>

static int failures, alive;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); failures++; } else printf("ok: %s\n", msg); } while (0)

@interface Value : NSObject
@end
@implementation Value
- (instancetype)init { alive++; return [super init]; }
- (void)dealloc { alive--; [super dealloc]; }
@end

int main(void) {
	@autoreleasepool {
		nw_protocol_definition_t definition = nw_framer_create_definition("a", NW_FRAMER_CREATE_FLAGS_DEFAULT, ^nw_framer_start_result_t(nw_framer_t framer) {
			return nw_framer_start_result_ready;
		});
		Value *value = [Value new];

		nw_framer_message_t message = nw_framer_protocol_create_message(definition);
		nw_framer_message_set_object_value(message, "key", value);
		id copy = nw_framer_message_copy_object_value(message, "key");
		CHECK(copy == value, "an object value of a message");
		[copy release];
		CHECK(nw_framer_message_copy_object_value(message, "other") == nil, "no value for another key of a message");
		CHECK(nw_framer_message_access_value(message, "key", ^bool(const void *pointer) { return pointer == NULL; }), "an object is no pointer value");
		nw_framer_message_set_value(message, "pointer", (void *)1, NULL);
		CHECK(nw_framer_message_copy_object_value(message, "pointer") == nil, "a pointer is no object value");
		nw_framer_message_set_object_value(message, "key", nil);
		CHECK(nw_framer_message_copy_object_value(message, "key") == nil, "nil removes the object value of a message");
		nw_framer_message_set_object_value(message, "key", value);

		nw_protocol_options_t options = nw_framer_create_options(definition);
		nw_framer_options_set_object_value(options, "key", value);
		copy = nw_framer_options_copy_object_value(options, "key");
		CHECK(copy == value, "an object value of options");
		[copy release];
		CHECK(nw_framer_options_copy_object_value(options, "other") == nil, "no value for another key of options");
		nw_framer_options_set_object_value(options, "key", nil);
		CHECK(nw_framer_options_copy_object_value(options, "key") == nil, "nil removes the object value of options");
		nw_framer_options_set_object_value(options, "key", value);

		[value release];
		CHECK(alive == 1, "messages and options retain the object");
		nw_release(options);
		nw_release(message);
	}
	CHECK(alive == 0, "messages and options release the object");

	printf(failures ? "FAILED (%d)\n" : "PASSED\n", failures);
	return failures != 0;
}
