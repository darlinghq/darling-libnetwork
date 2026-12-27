/*
 This file is part of Darling.

 Copyright (C) 2020 Lubos Dolezel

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

#include <nw/internal/framer.h>
#include <nw/internal/connection.h>
#include <nw/internal/protocol_definition.h>
#include <nw/internal/protocol_metadata.h>
#include <nw/internal/protocol_options.h>
#include <nw/internal/stubs.h>
#include "darling_internal.h"

DARLING_NW_STUB(nw_framer_message_copy_original_message);
DARLING_NW_STUB(nw_framer_message_create_reply);

// A value of a message or of an options object: a pointer with an optional block that disposes of it, or an object.
@interface DarlingNWValue : NSObject {
@public
	void *value;
	nw_framer_message_dispose_value_t dispose;
	id object;
}
@end
@implementation DarlingNWValue
- (void)dealloc {
	if (dispose != nil)
		dispose(value);
	[dispose release];
	[object release];
	[super dealloc];
}
@end

static void set_value(NSMutableDictionary **values, const char *key, DarlingNWValue *value) {
	if (*values == nil)
		*values = [NSMutableDictionary new];
	if (value != nil)
		[*values setObject:value forKey:@(key)];
	else
		[*values removeObjectForKey:@(key)];
	[value release];
}

static void set_object(NSMutableDictionary **values, const char *key, id object) {
	DarlingNWValue *value = object != nil ? [DarlingNWValue new] : nil;
	if (value != nil)
		value->object = [object retain];
	set_value(values, key, value);
}

static id copy_object(NSDictionary *values, const char *key) {
	DarlingNWValue *value = [values objectForKey:@(key)];
	return value != nil ? [value->object retain] : nil;
}

@implementation _NW_CONCRETE_IMPL(nw_framer)

DARLING_NW_CLASS_STUB;

- (instancetype)initWithOptions:(nw_protocol_options_t)o connection:(NWConcrete_nw_connection *)c {
	self = [super init];
	options = (nw_protocol_options_t)[(id)o retain];
	connection = c;
	parameters = (nw_parameters_t)[(id)c->parameters retain];
	remote = [c copyRemoteAddress];
	local = [c copyLocalAddress];
	queue = c->io;
	dispatch_retain(queue);
	input = [NSMutableData new];
	inputEnds = [NSMutableIndexSet new];
	return self;
}

- (void)dealloc {
	[(id)options release];
	[(id)parameters release];
	[(id)remote release];
	[(id)local release];
	[(id)pendingMessage release];
	[input release];
	[inputEnds release];
	dispatch_release(queue);
	[super dealloc];
}

- (void)start {
	started = true;
	nw_framer_start_handler_t handler = ((NWConcrete_nw_protocol_definition *)((NWConcrete_nw_protocol_options *)options)->definition)->start_handler;
	if (handler((nw_framer_t)self) == nw_framer_start_result_ready)
		ready = true;
	[self processInput];
}

- (size_t)untilInputEnd {
	return inputEnds.count > 0 ? [inputEnds indexGreaterThanIndex:inputOffset] - inputOffset : SIZE_MAX;
}

// Hands the input that has arrived to the handler, or past it.
- (void)processInput {
	while (started && !stopped && inputOffset < input.length) {
		size_t available = input.length - inputOffset;
		if (pendingLength > 0 || passInput) {
			size_t length = passInput ? MIN(available, [self untilInputEnd]) : MIN(available, pendingLength);
			NSData *data = [input subdataWithRange:NSMakeRange(inputOffset, length)];
			inputOffset += length;
			if (passInput) {
				[connection framer:self deliver:data message:NULL complete:[inputEnds containsIndex:inputOffset]];
			} else {
				pendingLength -= length;
				[connection framer:self deliver:data message:pendingMessage complete:pendingComplete && pendingLength == 0];
			}
			continue;
		}
		[self callInputHandler];
		// Input that the handler left is for its next call, unless it asked for all of it.
		if (!passInput)
			break;
	}
	[input replaceBytesInRange:NSMakeRange(0, inputOffset) withBytes:NULL length:0];
	if (inputEnds.count > 0 && inputOffset > 0) {
		[inputEnds removeIndexesInRange:NSMakeRange(0, inputOffset + 1)];
		[inputEnds shiftIndexesStartingAtIndex:inputOffset by:-(NSInteger)inputOffset];
	}
	inputOffset = 0;
	if (started && inputEnded && !inputEndPassed) {
		inputEndPassed = true;
		[connection framerEndedInput:self];
	}
}

- (void)callInputHandler {
	if (inputHandler == nil)
		return;
	// The result is a hint about how much input the handler waits for. It is not needed: the handler is called for
	// all new input, and nw_framer_parse_input tells it when there is too little.
	nw_framer_input_handler_t handler = [inputHandler retain];
	handler((nw_framer_t)self);
	[handler release];
}

- (void)input:(NSData *)data complete:(bool)complete {
	[input appendData:data];
	if (complete)
		[inputEnds addIndex:input.length];
	[self processInput];
}

- (void)endInput {
	inputEnded = true;
	// QUIRK: at the end of the stream the handler is called once more if it has left input unparsed, and is not told
	// about the end otherwise. Not documented. Evidence: black-box observation on macOS 26.7.3 (tier 2).
	// Test: nw-framer end-of-stream.
	[self processInput];
}

- (void)output:(NSData *)data message:(nw_framer_message_t)message complete:(bool)complete {
	if (passOutput) {
		[connection framer:self send:data];
		return;
	}
	// Without a handler nothing is written, which discards the message.
	if (outputHandler == nil || stopped)
		return;
	NSMutableData *collected = [NSMutableData new];
	nw_framer_output_handler_t handler = [outputHandler retain];
	output = data;
	outputOffset = 0;
	outputComplete = complete;
	written = collected;
	handler((nw_framer_t)self, message, data.length, complete);
	written = nil;
	output = nil;
	[handler release];
	// All output of one call goes down together, so that over UDP it is one datagram.
	[self write:collected];
	[collected release];
}

- (void)write:(NSData *)data {
	if (data.length == 0)
		return;
	if (written != nil)
		[written appendData:data];
	else
		[connection framer:self send:data];
}

// Asks the framer once. A stop handler that returns false finishes later, with nw_framer_mark_failed_with_error.
- (void)stop {
	if (stopped || !started)
		return;
	nw_framer_stop_handler_t handler = stopHandler;
	stopHandler = nil;
	if (handler == nil || handler((nw_framer_t)self))
		stopped = true;
	[handler release];
}

- (void)wakeup {
	nw_framer_wakeup_handler_t handler = [wakeupHandler retain];
	if (handler != nil && !stopped)
		handler((nw_framer_t)self);
	[handler release];
}

- (void)detach {
	connection = nil;
	if (wakeupTimer != NULL) {
		dispatch_source_cancel(wakeupTimer);
		dispatch_release(wakeupTimer);
		wakeupTimer = NULL;
	}
	if (cleanupHandler != nil)
		cleanupHandler((nw_framer_t)self);
	// The handlers usually hold the framer, so they have to go for it to be released.
	id handlers[] = { inputHandler, outputHandler, wakeupHandler, stopHandler, cleanupHandler };
	inputHandler = nil;
	outputHandler = nil;
	wakeupHandler = nil;
	stopHandler = nil;
	cleanupHandler = nil;
	for (size_t i = 0; i < sizeof(handlers) / sizeof(handlers[0]); i++)
		[handlers[i] release];
}

@end

static NWConcrete_nw_framer *concrete(nw_framer_t framer) { return (NWConcrete_nw_framer *)framer; }

// --- definition, options and messages ---

nw_protocol_definition_t nw_framer_create_definition(const char *identifier, uint32_t flags, nw_framer_start_handler_t start_handler) {
	NWConcrete_nw_protocol_definition *definition = [NWConcrete_nw_protocol_definition new];
	definition->identifier = strdup(identifier);
	definition->start_handler = [start_handler copy];
	return (nw_protocol_definition_t)definition;
}

nw_protocol_options_t nw_framer_create_options(nw_protocol_definition_t framer_definition) {
	nw_protocol_options_t options = darling_nw_protocol_options_create(DARLING_NW_PROTOCOL_FRAMER);
	((NWConcrete_nw_protocol_options *)options)->definition = (nw_protocol_definition_t)[(id)framer_definition retain];
	return options;
}

void nw_framer_options_set_object_value(nw_protocol_options_t options, const char *key, id value) {
	if (darling_nw_protocol_options_protocol(options) == DARLING_NW_PROTOCOL_FRAMER)
		set_object(&((NWConcrete_nw_protocol_options *)options)->values, key, value);
}

id nw_framer_options_copy_object_value(nw_protocol_options_t options, const char *key) {
	if (darling_nw_protocol_options_protocol(options) != DARLING_NW_PROTOCOL_FRAMER)
		return nil;
	return copy_object(((NWConcrete_nw_protocol_options *)options)->values, key);
}

nw_framer_message_t nw_framer_protocol_create_message(nw_protocol_definition_t definition) {
	NWConcrete_nw_protocol_metadata *message = [NWConcrete_nw_protocol_metadata new];
	message->definition = (nw_protocol_definition_t)[(id)definition retain];
	return (nw_framer_message_t)message;
}

nw_framer_message_t nw_framer_message_create(nw_framer_t framer) {
	return nw_framer_protocol_create_message(((NWConcrete_nw_protocol_options *)concrete(framer)->options)->definition);
}

// The output handler gets no message for content that was sent without one, so reading the values of NULL is allowed.
static NSDictionary *message_values(nw_framer_message_t message) {
	return message != NULL ? ((NWConcrete_nw_protocol_metadata *)message)->values : nil;
}

void nw_framer_message_set_value(nw_framer_message_t message, const char *key, void *value, nw_framer_message_dispose_value_t dispose_value) {
	DarlingNWValue *holder = value != NULL ? [DarlingNWValue new] : nil;
	if (holder != nil) {
		holder->value = value;
		holder->dispose = [dispose_value copy];
	}
	set_value(&((NWConcrete_nw_protocol_metadata *)message)->values, key, holder);
}

bool nw_framer_message_access_value(nw_framer_message_t message, const char *key, bool (^access_value)(const void *value)) {
	DarlingNWValue *holder = [message_values(message) objectForKey:@(key)];
	return holder != nil && access_value(holder->value);
}

void nw_framer_message_set_object_value(nw_framer_message_t message, const char *key, id value) {
	set_object(&((NWConcrete_nw_protocol_metadata *)message)->values, key, value);
}

id nw_framer_message_copy_object_value(nw_framer_message_t message, const char *key) {
	return copy_object(message_values(message), key);
}

// --- the framer ---

#define SETTER(_name, _ivar) \
	void nw_framer_set_ ## _name ## _handler(nw_framer_t framer, nw_framer_ ## _name ## _handler_t handler) { \
		/* A framer that is not in a connection any more gets no events, and must not hold on to a new handler. */ \
		if (concrete(framer)->connection == nil) \
			return; \
		id old = concrete(framer)->_ivar; \
		concrete(framer)->_ivar = [handler copy]; \
		[old release]; \
	}

SETTER(input, inputHandler)
SETTER(output, outputHandler)
SETTER(wakeup, wakeupHandler)
SETTER(stop, stopHandler)
SETTER(cleanup, cleanupHandler)

void nw_framer_mark_ready(nw_framer_t framer) {
	concrete(framer)->ready = true;
}

bool nw_framer_prepend_application_protocol(nw_framer_t framer, nw_protocol_options_t protocol_options) {
	NWConcrete_nw_framer *f = concrete(framer);
	return !f->ready && !f->stopped && [f->connection framer:f prepend:protocol_options];
}

void nw_framer_mark_failed_with_error(nw_framer_t framer, int error_code) {
	NWConcrete_nw_framer *f = concrete(framer);
	if (f->stopped)
		return;
	f->stopped = true;
	[f->connection framerFailed:error_code];
}

// The first message in the buffer ends after untilEnd bytes: more than that only goes to the completion if the minimum
// asks for it.
static bool parse(uint8_t *bytes, size_t length, size_t untilEnd, size_t minimum, size_t maximum, uint8_t *temp_buffer,
		size_t *cursor, nw_framer_parse_completion_t completion) {
	size_t available = length - *cursor;
	// QUIRK: when nothing is left and nothing is required, that is available, but the completion is not called. Not
	// documented. Evidence: black-box observation on macOS 26.7.3 (tier 2). Test: nw-framer parse.
	if (available == 0 && minimum == 0)
		return true;
	if (available < minimum) {
		// QUIRK: the completion is called without a buffer when the length is not available. Not documented.
		// Evidence: black-box observation on macOS 26.7.3 (tier 2). Test: nw-framer parse.
		completion(NULL, 0, false);
		return false;
	}
	size_t count = MIN(MIN(available, maximum), MAX(untilEnd, minimum));
	uint8_t *buffer = bytes + *cursor;
	if (temp_buffer != NULL)
		buffer = memcpy(temp_buffer, buffer, count);
	size_t parsed = completion(buffer, count, count == untilEnd);
	// The completion can have moved the cursor as well, by delivering input or writing output.
	*cursor = MIN(length, *cursor + MIN(parsed, count));
	return true;
}

bool nw_framer_parse_input(nw_framer_t framer, size_t minimum_incomplete_length, size_t maximum_length, uint8_t *temp_buffer, nw_framer_parse_completion_t completion) {
	NWConcrete_nw_framer *f = concrete(framer);
	// Input that is already promised to a message is not there to be parsed.
	size_t length = f->pendingLength > 0 ? f->inputOffset : f->input.length;
	return parse(f->input.mutableBytes, length, [f untilInputEnd], minimum_incomplete_length, maximum_length, temp_buffer, &f->inputOffset, completion);
}

void nw_framer_deliver_input(nw_framer_t framer, const uint8_t *input_buffer, size_t input_length, nw_framer_message_t message, bool is_complete) {
	NWConcrete_nw_framer *f = concrete(framer);
	if (!f->stopped)
		[f->connection framer:f deliver:[NSData dataWithBytes:input_buffer length:input_length] message:message complete:is_complete];
}

// Returns whether all of the input was there. If not, the rest is delivered as it arrives, before the input handler is
// called again.
bool nw_framer_deliver_input_no_copy(nw_framer_t framer, size_t input_length, nw_framer_message_t message, bool is_complete) {
	NWConcrete_nw_framer *f = concrete(framer);
	if (f->connection == nil || f->stopped || f->pendingLength > 0)
		return false;
	size_t length = MIN(input_length, f->input.length - f->inputOffset);
	if (length > 0 || input_length == 0) {
		NSData *data = [f->input subdataWithRange:NSMakeRange(f->inputOffset, length)];
		f->inputOffset += length;
		[f->connection framer:f deliver:data message:message complete:is_complete && length == input_length];
	}
	if (length == input_length)
		return true;
	[(id)message retain];
	[(id)f->pendingMessage release];
	f->pendingMessage = message;
	f->pendingLength = input_length - length;
	f->pendingComplete = is_complete;
	return false;
}

void nw_framer_pass_through_input(nw_framer_t framer) {
	concrete(framer)->passInput = true;
}

bool nw_framer_parse_output(nw_framer_t framer, size_t minimum_incomplete_length, size_t maximum_length, uint8_t *temp_buffer, nw_framer_parse_completion_t completion) {
	NWConcrete_nw_framer *f = concrete(framer);
	size_t untilEnd = f->outputComplete ? f->output.length - f->outputOffset : SIZE_MAX;
	return parse((uint8_t *)f->output.bytes, f->output.length, untilEnd, minimum_incomplete_length, maximum_length, temp_buffer, &f->outputOffset, completion);
}

void nw_framer_write_output(nw_framer_t framer, const uint8_t *output_buffer, size_t output_length) {
	[concrete(framer) write:[NSData dataWithBytes:output_buffer length:output_length]];
}

void nw_framer_write_output_data(nw_framer_t framer, dispatch_data_t output_data) {
	[concrete(framer) write:darling_nw_flatten(output_data)];
}

// Returns false, writing nothing, when the message has less content left.
bool nw_framer_write_output_no_copy(nw_framer_t framer, size_t output_length) {
	NWConcrete_nw_framer *f = concrete(framer);
	if (output_length > f->output.length - f->outputOffset)
		return false;
	[f->written appendBytes:(const uint8_t *)f->output.bytes + f->outputOffset length:output_length];
	f->outputOffset += output_length;
	return true;
}

void nw_framer_pass_through_output(nw_framer_t framer) {
	concrete(framer)->passOutput = true;
}

// There is one wakeup: scheduling it again replaces the time.
void nw_framer_schedule_wakeup(nw_framer_t framer, uint64_t milliseconds) {
	NWConcrete_nw_framer *f = concrete(framer);
	if (f->connection == nil)
		return;
	if (f->wakeupTimer == NULL) {
		f->wakeupTimer = dispatch_source_create(DISPATCH_SOURCE_TYPE_TIMER, 0, 0, f->queue);
		__block NWConcrete_nw_framer *unretained = f; // detach cancels the timer on this queue
		dispatch_source_set_event_handler(f->wakeupTimer, ^{
			[unretained->connection performFraming:^{ [unretained wakeup]; }];
		});
		dispatch_resume(f->wakeupTimer);
	}
	dispatch_time_t when = milliseconds < INT64_MAX / NSEC_PER_MSEC ? dispatch_time(DISPATCH_TIME_NOW, milliseconds * NSEC_PER_MSEC) : DISPATCH_TIME_FOREVER;
	dispatch_source_set_timer(f->wakeupTimer, when, DISPATCH_TIME_FOREVER, 0);
}

void nw_framer_async(nw_framer_t framer, nw_framer_block_t async_block) {
	NWConcrete_nw_framer *f = concrete(framer);
	dispatch_async(f->queue, ^{
		if (f->connection != nil)
			[f->connection performFraming:async_block];
		else
			async_block();
	});
}

nw_endpoint_t nw_framer_copy_remote_endpoint(nw_framer_t framer) {
	return (nw_endpoint_t)[(id)concrete(framer)->remote retain];
}

nw_endpoint_t nw_framer_copy_local_endpoint(nw_framer_t framer) {
	return (nw_endpoint_t)[(id)concrete(framer)->local retain];
}

nw_parameters_t nw_framer_copy_parameters(nw_framer_t framer) {
	return (nw_parameters_t)[(id)concrete(framer)->parameters retain];
}

nw_protocol_options_t nw_framer_copy_options(nw_framer_t framer) {
	return (nw_protocol_options_t)[(id)concrete(framer)->options retain];
}
