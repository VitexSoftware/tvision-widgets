#pragma once

// Broadcasts sent by widgets to their owner, with infoPtr = the widget.
// The range can be moved at build time if it collides with application ids.
#ifndef TVW_CMD_BASE
#define TVW_CMD_BASE 54000
#endif

namespace tvw {

constexpr unsigned short cmValueChanged = TVW_CMD_BASE + 0;
constexpr unsigned short cmListActivated = TVW_CMD_BASE + 1;
constexpr unsigned short cmQueryChanged = TVW_CMD_BASE + 2;

} // namespace tvw
