#pragma once

#include <cstdint>

// Color constants matching the Python openpyxl styles
// libxlsxwriter uses 0xRRGGBB format

namespace regtech {
namespace colors {

// Header
constexpr uint32_t HEADER_BG    = 0x366092; // Dark Blue
constexpr uint32_t HEADER_FG    = 0xFFFFFF; // White

// Severity: Critical
constexpr uint32_t CRITICAL_BG  = 0xFFC7CE; // Red background
constexpr uint32_t CRITICAL_FG  = 0x9C0006; // Red text

// Severity: Major
constexpr uint32_t MAJOR_BG     = 0xFFEB9C; // Orange/Yellow background
constexpr uint32_t MAJOR_FG     = 0x9C5700; // Orange text

// Severity: Minor
constexpr uint32_t MINOR_BG     = 0xEBF1DE; // Greenish background
constexpr uint32_t MINOR_FG     = 0x006100; // Green text

// Status: Valid
constexpr uint32_t VALID_BG     = 0xC6EFCE; // Green background
constexpr uint32_t VALID_FG     = 0x006100; // Green text

// Status: Invalid
constexpr uint32_t INVALID_BG   = 0xFFC7CE; // Red background
constexpr uint32_t INVALID_FG   = 0x9C0006; // Red text

} // namespace colors
} // namespace regtech
