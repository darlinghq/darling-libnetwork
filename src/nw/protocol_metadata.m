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

#include <nw/internal/protocol_metadata.h>
#include <nw/internal/stubs.h>
#include <nw/framer.h>
#include <nw/protocol.h>

@implementation _NW_CONCRETE_IMPL(nw_protocol_metadata)

DARLING_NW_CLASS_STUB;

- (void)dealloc {
	[(id)definition release];
	[values release];
	[super dealloc];
}

@end

// nw_protocol_metadata_access_handle is in darling_tls.m.
DARLING_NW_STUB(nw_protocol_metadata_copy_identifier);
DARLING_NW_STUB(nw_protocol_metadata_copy_message_options);
DARLING_NW_STUB(nw_protocol_metadata_copy_original);
DARLING_NW_STUB(nw_protocol_metadata_create);
DARLING_NW_STUB(nw_protocol_metadata_create_reply);
DARLING_NW_STUB(nw_protocol_metadata_create_singleton);
DARLING_NW_STUB_FUNCTION(bool, nw_protocol_metadata_is_ip, (nw_protocol_metadata_t NW_NON_NULL metadata));
DARLING_NW_STUB(nw_protocol_metadata_is_quic_connection);
DARLING_NW_STUB(nw_protocol_metadata_is_quic_stream);
DARLING_NW_STUB_FUNCTION(bool, nw_protocol_metadata_is_tcp, (nw_protocol_metadata_t NW_NON_NULL metadata));
DARLING_NW_STUB_FUNCTION(bool, nw_protocol_metadata_is_tls, (nw_protocol_metadata_t NW_NON_NULL metadata));
DARLING_NW_STUB_FUNCTION(bool, nw_protocol_metadata_is_udp, (nw_protocol_metadata_t NW_NON_NULL metadata));
DARLING_NW_STUB(nw_protocol_metadata_is_ws);
DARLING_NW_STUB(nw_protocol_metadata_set_original);
DARLING_NW_STUB(nw_protocol_metadata_supports_replies);

// The metadata objects are framer messages and, in darling_tls.m, those of TLS.
bool nw_protocol_metadata_is_framer_message(nw_protocol_metadata_t metadata) {
	return [(id)metadata isKindOfClass:[NWConcrete_nw_protocol_metadata class]];
}

nw_protocol_definition_t nw_protocol_metadata_copy_definition(nw_protocol_metadata_t metadata) {
	if (!nw_protocol_metadata_is_framer_message(metadata))
		return nw_protocol_copy_tls_definition();
	return (nw_protocol_definition_t)[(id)((NWConcrete_nw_protocol_metadata *)metadata)->definition retain];
}
