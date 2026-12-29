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

#ifndef _NW_INTERNAL_CONNECTION_H_
#define _NW_INTERNAL_CONNECTION_H_

#include <nw/base.h>
#include <nw/connection.h>
#include <nw/internal/establishment_report.h>
#include <nw/internal/data_transfer_report.h>
#include <sys/socket.h>

typedef struct darling_nw_tls *darling_nw_tls_t;

@interface _NW_CONCRETE(nw_connection) {
@public
	nw_endpoint_t endpoint;
	nw_parameters_t parameters;
	dispatch_queue_t userQueue;
	nw_connection_state_changed_handler_t stateHandler;
	dispatch_queue_t io;
	bool started;

	// Everything below belongs to the io queue.
	int phase;
	bool cancelled;
	bool udp;
	NSMutableArray *addresses;
	NSUInteger addressIndex;
	int lastErrno;
	nw_error_t lastError;
	int fd;
	dispatch_source_t readSource, writeSource;
	bool readSuspended, writeSuspended;
	darling_nw_tls_t tls;
	int tlsWant;
	NSMutableArray *receives, *sends;
	NSMutableData *rbuf;
	NSMutableData *udpPending;
	bool eof, eofDelivered, finSent;
	int rerrDomain, rerrCode;
	uint8_t *scratch;
	nw_content_context_t rxContext;
	struct darling_nw_establishment_metrics establishmentMetrics;
	nw_establishment_report_t establishmentReport;
	uint64_t preparingAt;
	uint64_t socketAttemptAt;
	uint64_t tlsHandshakeAt;
	struct darling_nw_transfer_counts transferCounts;
	struct sockaddr_storage transferLocalAddress;

	NSMutableArray *framers; // from the transport up; nil when the stack has none, or none is running
	int framingDepth; // above 0 while framers are being called
	bool framerFailed;
	int framerError;
	bool hasFramers;
	NSMutableArray *framedSends; // application content that has not gone through the framers yet
	id framedSend; // the one that is going through them
	NSMutableArray *inbound; // messages from the framers, for the application
	NSMutableArray *openInbound; // those that are not complete, also when all content so far is received
	bool inboundEnded;
}

// Runs a block that calls framers, then acts on what they did. For framers and on the io queue only, like the rest.
- (void)performFraming:(dispatch_block_t)block;
- (void)framer:(id)framer deliver:(NSData *)data message:(nw_protocol_metadata_t)message complete:(bool)complete;
- (void)framerEndedInput:(id)framer;
- (void)framer:(id)framer send:(NSData *)data;
- (bool)framer:(id)framer prepend:(nw_protocol_options_t)options;
- (void)framerFailed:(int)code;
- (nw_endpoint_t)copyLocalAddress;
- (nw_endpoint_t)copyRemoteAddress;

@end

#endif // _NW_INTERNAL_CONNECTION_H_
