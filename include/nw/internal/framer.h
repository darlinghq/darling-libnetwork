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

#ifndef _NW_INTERNAL_FRAMER_H_
#define _NW_INTERNAL_FRAMER_H_

#include <nw/base.h>
#include <nw/framer.h>

@class NWConcrete_nw_connection;

// One custom protocol in a connection. Everything belongs to the connection's io queue.
@interface _NW_CONCRETE(nw_framer) {
@public
	NWConcrete_nw_connection *connection; // not retained; NULL once the connection has let go of the framer
	dispatch_queue_t queue;
	nw_protocol_options_t options;
	// Of the connection. They stay valid for the cleanup handler, when it is gone.
	nw_parameters_t parameters;
	nw_endpoint_t remote, local;
	nw_framer_input_handler_t inputHandler;
	nw_framer_output_handler_t outputHandler;
	nw_framer_wakeup_handler_t wakeupHandler;
	nw_framer_stop_handler_t stopHandler;
	nw_framer_cleanup_handler_t cleanupHandler;
	dispatch_source_t wakeupTimer;
	bool started, ready, stopped;

	NSMutableData *input; // received and, from inputOffset on, not parsed yet
	size_t inputOffset;
	NSMutableIndexSet *inputEnds; // where messages of the protocol below, such as datagrams, end in it
	bool inputEnded, inputEndPassed;
	bool passInput, passOutput;
	size_t pendingLength; // what nw_framer_deliver_input_no_copy still has to deliver
	nw_framer_message_t pendingMessage;
	bool pendingComplete;

	NSData *output; // the content the output handler is looking at
	size_t outputOffset;
	bool outputComplete;
	NSMutableData *written; // collects what the output handler writes
}

- (instancetype)initWithOptions:(nw_protocol_options_t)o connection:(NWConcrete_nw_connection *)c;
- (void)start;
- (void)input:(NSData *)data complete:(bool)complete;
- (void)endInput;
- (void)output:(NSData *)data message:(nw_framer_message_t)message complete:(bool)complete;
- (void)stop;
- (void)detach;

@end

#endif // _NW_INTERNAL_FRAMER_H_
