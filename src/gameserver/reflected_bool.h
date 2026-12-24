#pragma once
#include "engine.h"
#include "memory.h"

namespace reflected {
struct BoolField {
    int offset = -1;
    uint8_t mask = 0, value = 0;
    explicit operator bool() const { return offset >= 0 && mask && value; }
};

// OT6.5 UBoolProperty constructor: FieldSize/ByteOffset/ByteMask/FieldMask at 0x50..0x53.
inline BoolField Boolean(uintptr_t owner, const char* name, int limit) {
    auto property = engine::FindPropertyOn(owner, name);
    if (!engine::IsA(property, "BoolProperty")) return {};
    int offset = mem::ReadOr<int32_t>(property + 0x3c, -1);
    int size = mem::ReadOr<int32_t>(property + 0x24);
    auto bytes = mem::ReadOr<uint8_t>(property + 0x50);
    auto byte = mem::ReadOr<uint8_t>(property + 0x51);
    auto value = mem::ReadOr<uint8_t>(property + 0x52);
    auto mask = mem::ReadOr<uint8_t>(property + 0x53);
    if (offset < 0 || size <= 0 || bytes == 0 || byte >= size || offset >= limit ||
        byte >= limit - offset || !value || !mask || (value & mask) != value) return {};
    return { offset + byte, mask, value };
}
inline bool Get(BoolField field, uintptr_t base) {
    return field && base && (mem::ReadOr<uint8_t>(base + field.offset) & field.mask) != 0;
}
} // namespace reflected
