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

#ifndef _NW_INTERNAL_DATA_TRANSFER_REPORT_H_
#define _NW_INTERNAL_DATA_TRANSFER_REPORT_H_

#include <nw/base.h>
#include <nw/connection.h>
#include <nw/data_transfer_report.h>
#include <stdatomic.h>

struct darling_nw_transfer_counts {
    uint64_t received_application;
    uint64_t sent_application;
    uint64_t received_transport;
    uint64_t sent_transport;
};

@interface _NW_CONCRETE(nw_data_transfer_report) {
@public
    nw_connection_t connection;
    struct darling_nw_transfer_counts counts;
    nw_interface_t interface;
    uint64_t duration_ms;
    atomic_bool collected;
}
@end

#endif // _NW_INTERNAL_DATA_TRANSFER_REPORT_H_
