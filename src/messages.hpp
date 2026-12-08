#pragma once
#include <cstddef>
#include <cstdint>

constexpr const char* controller_service = "orbisafe_controller";
constexpr std::uint16_t msg_reading = 1000;
constexpr std::uint16_t msg_reset = 1001;
constexpr std::size_t raw_size = 16;
constexpr std::uint16_t status_ok =0;
constexpr std::uint16_t status_unknown_type = 1;
constexpr std::uint16_t status_old_sequence = 2;

struct Request{
    std::uint16_t type;
    std::uint32_t sequence;
    std::uint32_t timestamp_ms;
    std::uint64_t sent_ns;
    char raw[raw_size];
};

struct Reply{
    std::uint32_t sequence;
    std::uint16_t status;
    std::uint16_t valid;
    std::uint16_t state;
    std::uint16_t command;
};