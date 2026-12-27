// Copyright (c) 2017-2022 Luis Peñaranda. All rights reserved.
//
// This file is part of paddlefish.
//
// Paddlefish is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 2.1 of the License, or
// (at your option) any later version.
//
// Paddlefish is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public License
// along with paddlefish.  If not, see <http://www.gnu.org/licenses/>.

#include <paddlefish/colorspace_properties.h>

namespace paddlefish {

ColorspaceProperties::ColorspaceProperties(Type cs_type,
                                           unsigned cs_channels,
                                           const std::string &cs_string):
colorspace_type(cs_type),
colorspace_channels(cs_channels),
colorspace_string(cs_string) { }

ColorspaceProperties::ColorspaceProperties() {}

ColorspaceProperties::~ColorspaceProperties() {}

} // namespace paddlefish

// vim: ts=2:sw=2:expandtab
