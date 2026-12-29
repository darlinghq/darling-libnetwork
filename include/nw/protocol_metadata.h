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

#ifndef _NW_PROTOCOL_METADATA_H_
#define _NW_PROTOCOL_METADATA_H_

#include <nw/base.h>
#include <nw/protocol_definition.h>

_NW_OPAQUE(nw_protocol_metadata);

NW_RETURNS_RETAINED nw_protocol_definition_t NW_NON_NULL nw_protocol_metadata_copy_definition(nw_protocol_metadata_t NW_NON_NULL metadata) NW_AVAILABLE_2018;
bool nw_protocol_metadata_access_handle(void *metadata, bool (^access_block)(void *handle));
// generated stubs, for building Darling only: SDK consumers declare the
// libnetwork functions they use themselves
#ifdef DARLING
void* nw_protocol_metadata_copy_identifier(void);
void* nw_protocol_metadata_copy_message_options(void);
void* nw_protocol_metadata_copy_original(void);
void* nw_protocol_metadata_create(void);
void* nw_protocol_metadata_create_reply(void);
void* nw_protocol_metadata_create_singleton(void);
#endif // DARLING
bool nw_protocol_metadata_is_ip(nw_protocol_metadata_t NW_NON_NULL metadata) NW_AVAILABLE_2018;
// generated stubs, for building Darling only: SDK consumers declare the
// libnetwork functions they use themselves
#ifdef DARLING
void* nw_protocol_metadata_is_quic_connection(void);
void* nw_protocol_metadata_is_quic_stream(void);
#endif // DARLING
bool nw_protocol_metadata_is_tcp(nw_protocol_metadata_t NW_NON_NULL metadata) NW_AVAILABLE_2018;
bool nw_protocol_metadata_is_tls(nw_protocol_metadata_t NW_NON_NULL metadata) NW_AVAILABLE_2018;
bool nw_protocol_metadata_is_udp(nw_protocol_metadata_t NW_NON_NULL metadata) NW_AVAILABLE_2018;
// generated stubs, for building Darling only: SDK consumers declare the
// libnetwork functions they use themselves
#ifdef DARLING
void* nw_protocol_metadata_is_ws(void);
void* nw_protocol_metadata_set_original(void);
void* nw_protocol_metadata_supports_replies(void);
#endif // DARLING

#endif // _NW_PROTOCOL_METADATA_H_
