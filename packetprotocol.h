#ifndef PACKETPROTOCOL_H
#define PACKETPROTOCOL_H

#include <array>
#include <cstddef>
#include <cstdint>

namespace PacketProtocol {

constexpr std::uint8_t header = 0xAA;
constexpr std::uint8_t packetLength = 8;
constexpr int minValue = -100;
constexpr int maxValue = 100;
constexpr int valueStep = 10;

// MSB to LSB: Pulse, Control, K3_1, K3_2, K6_1, K6_2.
using EnableStates = std::array<bool, 6>;
// K1_1, K1_2, K2_1, K2_2, in wire order.
using ChannelValues = std::array<std::int8_t, 4>;
using Packet = std::array<std::uint8_t, packetLength>;

// CRC-8/SMBUS (poly 0x07, init 0x00, MSB first, xorout 0x00).
constexpr std::uint8_t crc8(const std::uint8_t *bytes, std::size_t length)
{
    std::uint8_t crc = 0;
    for (std::size_t i = 0; i < length; ++i)
    {
        crc ^= bytes[i];
        for (int bit = 0; bit < 8; ++bit)
        {
            const auto polynomial = (crc & 0x80) ? 0x07 : 0x00;
            crc = static_cast<std::uint8_t>((crc << 1) ^ polynomial);
        }
    }
    return crc;
}

constexpr Packet encode(const EnableStates &states, const ChannelValues &values)
{
    std::uint8_t enable = 0;
    for (std::size_t i = 0; i < states.size(); ++i)
    {
        if (states[i])
            enable |= static_cast<std::uint8_t>(0x80u >> i);
    }

    Packet packet{header, packetLength, enable};
    for (std::size_t i = 0; i < values.size(); ++i)
        packet[3 + i] = static_cast<std::uint8_t>(values[i]);

    // Appending this CRC gives a zero residue across all eight wire bytes.
    packet.back() = crc8(packet.data(), packet.size() - 1);
    return packet;
}

} // namespace PacketProtocol

#endif
