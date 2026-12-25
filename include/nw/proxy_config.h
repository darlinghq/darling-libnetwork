/*
 This file is part of Darling.

 Copyright (C) 2026 Lubos Dolezel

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

#ifndef _NW_PROXY_CONFIG_H_
#define _NW_PROXY_CONFIG_H_

#include <nw/base.h>
#include <nw/endpoint.h>
#include <nw/protocol_options.h>

_NW_OPAQUE(nw_proxy_config);

// A proxy configuration. Darling's connections do not use proxies yet, so it only keeps what it was given.
NW_RETURNS_RETAINED nw_proxy_config_t NW_NON_NULL nw_proxy_config_create_http_connect(
	nw_endpoint_t NW_NON_NULL proxy_endpoint, nw_protocol_options_t NW_NULLABLE proxy_tls_options);
void nw_proxy_config_add_match_domain(nw_proxy_config_t NW_NON_NULL config, const char * NW_NON_NULL match_domain);

#endif // _NW_PROXY_CONFIG_H_
