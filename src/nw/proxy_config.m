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

#include <nw/internal/proxy_config.h>

@implementation _NW_CONCRETE_IMPL(nw_proxy_config)

- (void)dealloc {
	[endpoint release];
	[tls_options release];
	[match_domains release];
	[super dealloc];
}

@end

nw_proxy_config_t nw_proxy_config_create_http_connect(nw_endpoint_t proxy_endpoint,
                                                      nw_protocol_options_t proxy_tls_options) {
	NWConcrete_nw_proxy_config *config = [NWConcrete_nw_proxy_config new];
	config->endpoint = [(id)proxy_endpoint retain];
	config->tls_options = [(id)proxy_tls_options retain];
	config->match_domains = [NSMutableArray new];
	return (nw_proxy_config_t)config;
}

void nw_proxy_config_add_match_domain(nw_proxy_config_t config, const char *match_domain) {
	if (!config || !match_domain)
		return;
	NSString *domain = [NSString stringWithUTF8String:match_domain];
	if (domain)
		[((NWConcrete_nw_proxy_config *)config)->match_domains addObject:domain];
}
